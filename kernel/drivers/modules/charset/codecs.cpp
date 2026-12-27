#include "codecs.h"

namespace xv::drivers::charset
{
namespace
{
struct Range { unsigned scalar, index, count; };
#include "gb_tables.inc"

struct Legacy
{
  const unsigned short *decode;
  const unsigned *encode;
  unsigned count;
};

template <unsigned N>
constexpr Legacy legacy(const unsigned short *decode, const unsigned (&encode)[N])
{
  return {decode, encode, N};
}

constexpr Legacy legacy_tables[]{
  legacy(gb2312_decode, gb2312_encode),
  legacy(gbk_decode, gbk_encode),
  legacy(gb18030_decode, gb18030_encode)
};

bool unicode(unsigned value)
{
  return value <= 0x10ffff && (value < 0xd800 || value > 0xdfff);
}

unsigned byte(View input, unsigned index)
{
  return static_cast<unsigned char>(input.data[index]);
}

Scalar decode_utf8(View input)
{
  const unsigned first = byte(input, 0);
  if (first < 0x80)
    return {Status::Ok, first, 1};
  if (first < 0xc2 || first > 0xf4)
    return {};
  const unsigned length = first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
  if (input.size < length)
    return {};
  unsigned value = first & (0x7f >> length);
  for (unsigned i = 1; i < length; ++i)
  {
    const unsigned next = byte(input, i);
    if ((next & 0xc0) != 0x80)
      return {};
    value = (value << 6) | (next & 0x3f);
  }
  constexpr unsigned minimum[]{0, 0, 0x80, 0x800, 0x10000};
  return value >= minimum[length] && unicode(value) ? Scalar{Status::Ok, value, length} : Scalar{};
}

unsigned unit(View input, unsigned count, bool little)
{
  unsigned value = 0;
  for (unsigned i = 0; i < count; ++i)
    value = (value << 8) | byte(input, little ? count - i - 1 : i);
  return value;
}

Scalar decode_utf16(View input, bool little)
{
  if (input.size < 2)
    return {};
  const unsigned first = unit(input, 2, little);
  if (unicode(first))
    return {Status::Ok, first, 2};
  if (first > 0xdbff || input.size < 4)
    return {};
  const unsigned second = unit({input.data + 2, input.size - 2}, 2, little);
  if (second < 0xdc00 || second > 0xdfff)
    return {};
  return {Status::Ok, 0x10000 + ((first - 0xd800) << 10) + second - 0xdc00, 4};
}

Scalar decode_utf32(View input, bool little)
{
  if (input.size < 4)
    return {};
  const unsigned value = unit(input, 4, little);
  return unicode(value) ? Scalar{Status::Ok, value, 4} : Scalar{};
}

template <unsigned Range::*Key, unsigned N>
const Range *find_range(const Range (&ranges)[N], unsigned value)
{
  unsigned low = 0, high = N;
  while (low < high)
  {
    const unsigned mid = low + (high - low) / 2;
    const unsigned start = ranges[mid].*Key;
    if (value < start)
      high = mid;
    else if (value - start >= ranges[mid].count)
      low = mid + 1;
    else
      return &ranges[mid];
  }
  return nullptr;
}

const Legacy &legacy_table(Encoding encoding)
{
  return legacy_tables[unsigned(encoding) - unsigned(Encoding::Gb2312)];
}

Scalar decode_gb(Encoding encoding, View input)
{
  const unsigned first = byte(input, 0);
  if (first < 0x80)
    return {Status::Ok, first, 1};
  if (first < 0x81 || first > 0xfe || input.size < 2)
    return {};
  const unsigned second = byte(input, 1);
  if (encoding == Encoding::Gb18030 && second >= 0x30 && second <= 0x39)
  {
    if (input.size < 4)
      return {};
    const unsigned third = byte(input, 2), fourth = byte(input, 3);
    if (third < 0x81 || third > 0xfe || fourth < 0x30 || fourth > 0x39)
      return {};
    const unsigned index = (((first - 0x81) * 10 + second - 0x30) * 126 + third - 0x81) * 10 + fourth - 0x30;
    if (auto *range = find_range<&Range::index>(gb18030_index, index))
      return {Status::Ok, range->scalar + index - range->index, 4};
    return {};
  }
  if (second < 0x40 || second == 0x7f || second > 0xfe)
    return {};
  const unsigned index = (first - 0x81) * 190 + second - 0x40 - (second > 0x7f);
  const unsigned scalar = legacy_table(encoding).decode[index];
  return scalar ? Scalar{Status::Ok, scalar, 2} : Scalar{};
}

void put_unit(unsigned char *out, unsigned count, unsigned value, bool little)
{
  for (unsigned i = 0; i < count; ++i)
    out[little ? i : count - i - 1] = static_cast<unsigned char>(value >> (8 * i));
}

Encoded encode_utf8(unsigned value)
{
  unsigned count = value < 0x80 ? 1 : value < 0x800 ? 2 : value < 0x10000 ? 3 : 4;
  Encoded out{Status::Ok, {}, count};
  for (unsigned i = count; i > 1; --i)
  {
    out.bytes[i - 1] = 0x80 | (value & 0x3f);
    value >>= 6;
  }
  constexpr unsigned prefix[]{0, 0, 0xc0, 0xe0, 0xf0};
  out.bytes[0] = prefix[count] | value;
  return out;
}

Encoded encode_utf16(unsigned value, bool little)
{
  Encoded out{Status::Ok, {}, 2};
  if (value < 0x10000)
  {
    put_unit(out.bytes, 2, value, little);
    return out;
  }
  value -= 0x10000;
  out.size = 4;
  put_unit(out.bytes, 2, 0xd800 | (value >> 10), little);
  put_unit(out.bytes + 2, 2, 0xdc00 | (value & 0x3ff), little);
  return out;
}

Encoded encode_gb(Encoding encoding, unsigned scalar)
{
  if (scalar < 0x80)
    return {Status::Ok, {static_cast<unsigned char>(scalar)}, 1};
  const auto &table = legacy_table(encoding);
  unsigned low = 0, high = table.count;
  while (low < high)
  {
    const unsigned mid = low + (high - low) / 2;
    const unsigned pair = table.encode[mid];
    if ((pair >> 16) < scalar)
      low = mid + 1;
    else if ((pair >> 16) > scalar)
      high = mid;
    else
      return {Status::Ok, {static_cast<unsigned char>(pair >> 8), static_cast<unsigned char>(pair)}, 2};
  }
  if (encoding != Encoding::Gb18030)
    return {};
  const auto *range = find_range<&Range::scalar>(gb18030_scalar, scalar);
  if (!range)
    return {};
  unsigned index = range->index + scalar - range->scalar;
  Encoded out{Status::Ok, {}, 4};
  out.bytes[3] = 0x30 + index % 10;
  index /= 10;
  out.bytes[2] = 0x81 + index % 126;
  index /= 126;
  out.bytes[1] = 0x30 + index % 10;
  out.bytes[0] = 0x81 + index / 10;
  return out;
}
}

const char *name(Encoding encoding)
{
  constexpr const char *names[]{nullptr, "UTF-8", "UTF-16LE", "UTF-16BE",
    "UTF-32LE", "UTF-32BE", "GB2312", "GBK", "GB18030"};
  return unsigned(encoding) < sizeof(names) / sizeof(names[0]) ? names[unsigned(encoding)] : nullptr;
}

Scalar decode(Encoding encoding, View input)
{
  if (!input.data || !input.size)
    return {};
  switch (encoding)
  {
    case Encoding::Utf8: return decode_utf8(input);
    case Encoding::Utf16Le:
    case Encoding::Utf16Be: return decode_utf16(input, encoding == Encoding::Utf16Le);
    case Encoding::Utf32Le:
    case Encoding::Utf32Be: return decode_utf32(input, encoding == Encoding::Utf32Le);
    case Encoding::Gb2312:
    case Encoding::Gbk:
    case Encoding::Gb18030: return decode_gb(encoding, input);
    default: return {Status::InvalidEncoding};
  }
}

Encoded encode(Encoding encoding, unsigned scalar)
{
  if (!unicode(scalar))
    return {};
  switch (encoding)
  {
    case Encoding::Utf8: return encode_utf8(scalar);
    case Encoding::Utf16Le:
    case Encoding::Utf16Be: return encode_utf16(scalar, encoding == Encoding::Utf16Le);
    case Encoding::Utf32Le:
    case Encoding::Utf32Be:
    {
      Encoded out{Status::Ok, {}, 4};
      put_unit(out.bytes, 4, scalar, encoding == Encoding::Utf32Le);
      return out;
    }
    case Encoding::Gb2312:
    case Encoding::Gbk:
    case Encoding::Gb18030: return encode_gb(encoding, scalar);
    default: return {Status::InvalidEncoding};
  }
}
}
