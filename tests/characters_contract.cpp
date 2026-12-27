#include "kernel/drivers/modules/charset/codecs.h"
#include "kernel/io/characters.h"

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

import xv.characters;
import xv.routes;
import xv.memory_routes;

namespace
{
using namespace xv::characters;
unsigned allocations = 0;
int fail_after = -1;

void *allocate(unsigned long bytes, unsigned long alignment)
{
  if (fail_after == 0)
    return nullptr;
  if (fail_after > 0)
    --fail_after;
  void *memory = nullptr;
  if (posix_memalign(&memory, alignment < sizeof(void *) ? sizeof(void *) : alignment, bytes))
    return nullptr;
  ++allocations;
  return memory;
}

void release(void *memory)
{
  --allocations;
  std::free(memory);
}

View bytes(const char *data, unsigned long size)
{
  return {data, size};
}

void expect_conversion(Encoding from, View input, Encoding to, View expected)
{
  using namespace xv::routes;
  char buffer[32]{};
  if (expected.size)
  {
    buffer[0] = '/';
    auto too_small = characters_transcode.send(from, input, to, buffer, expected.size - 1);
    assert(too_small.status == Status::NoSpace && too_small.size == expected.size && buffer[0] == '/');
  }
  auto measured = characters_transcode.send(from, input, to, nullptr, 0);
  assert(measured.status == Status::Ok && measured.size == expected.size);
  auto result = characters_transcode.send(from, input, to, buffer, sizeof(buffer));
  assert(result.status == Status::Ok && result.size == expected.size);
  assert(!std::memcmp(buffer, expected.data, expected.size));
}
}

void wire_characters_for_test()
{
  using namespace xv::routes;
  using namespace xv::drivers;
  drivers_charset_available.bind([](Encoding encoding) { return charset::name(encoding) != nullptr; });
  drivers_charset_decode.bind(charset::decode);
  drivers_charset_encode.bind(charset::encode);
  memory_allocate_object.bind(allocate);
  memory_free_object.bind([](void *memory) { release(memory); return true; });
  memory_allocate_page.bind([](unsigned order) {
    assert(order == 0);
    return allocate(4096, 4096);
  });
  memory_free_page.bind([](void *memory, unsigned order) {
    assert(order == 0);
    release(memory);
  });
  xv::characters::wire_routes();
}

int run_characters_contract()
{
  using namespace xv::routes;
  constexpr View chinese{"\xe4\xb8\xad\xe6\x96\x87", 6};
  constexpr View gb{"\xd6\xd0\xce\xc4", 4};
  for (auto encoding : {Encoding::Gb2312, Encoding::Gbk, Encoding::Gb18030})
  {
    expect_conversion(encoding, gb, Encoding::Utf8, chinese);
    expect_conversion(Encoding::Utf8, chinese, encoding, gb);
  }
  constexpr View smile{"\xf0\x9f\x98\x80", 4};
  expect_conversion(Encoding::Utf8, smile, Encoding::Utf16Le, bytes("\x3d\xd8\x00\xde", 4));
  expect_conversion(Encoding::Utf16Be, bytes("\xd8\x3d\xde\x00", 4), Encoding::Utf8, smile);
  expect_conversion(Encoding::Utf8, smile, Encoding::Utf32Be, bytes("\x00\x01\xf6\x00", 4));
  expect_conversion(Encoding::Utf32Le, bytes("\x00\xf6\x01\x00", 4), Encoding::Utf8, smile);
  expect_conversion(Encoding::Gb18030, bytes("\x94\x39\xfc\x36", 4), Encoding::Utf8, smile);
  expect_conversion(Encoding::Utf8, smile, Encoding::Gb18030, bytes("\x94\x39\xfc\x36", 4));
  assert(characters_transcode.send(Encoding::Utf8, smile, Encoding::Gbk, nullptr, 0).status ==
         Status::Unrepresentable);
  for (auto bad : {bytes("\xc0\x80", 2), bytes("\xed\xa0\x80", 3), bytes("\xf4\x90\x80\x80", 4),
                   bytes("\xe4\xb8", 2)})
    assert(characters_transcode.send(Encoding::Utf8, bad, Encoding::Utf8, nullptr, 0).status ==
           Status::InvalidSequence);
  assert(characters_transcode.send(Encoding::Utf16Le, bytes("\x00\xd8", 2), Encoding::Utf8, nullptr, 0).status ==
         Status::InvalidSequence);
  assert(characters_transcode.send(Encoding::Gb18030, bytes("\x84\x31\xa5\x30", 4),
                                   Encoding::Utf8, nullptr, 0).status == Status::InvalidSequence);
  assert(characters_transcode.send(static_cast<Encoding>(99), {}, Encoding::Utf8, nullptr, 0).status ==
         Status::InvalidEncoding);

  Handle text{};
  assert(characters_create.send(Encoding::Gbk, gb, text) == Status::Ok);
  assert(characters_size.send(text) == chinese.size);
  auto view = characters_view.send(text, 0);
  assert(view.size == chinese.size && !std::memcmp(view.data, chinese.data, view.size) && !view.data[view.size]);
  assert(characters_retain.send(text) == text);
  characters_release.send(text);
  assert(characters_size.send(text) == chinese.size);
  characters_release.send(text);

  char long_text[12000];
  for (unsigned i = 0; i < sizeof(long_text); ++i)
    long_text[i] = static_cast<char>(i % 255);
  assert(characters_create.send(Encoding::Bytes, {long_text, sizeof(long_text)}, text) == Status::Ok);
  unsigned long offset = 0;
  while (offset < sizeof(long_text))
  {
    auto chunk = characters_view.send(text, offset);
    assert(chunk.size && !std::memcmp(chunk.data, long_text + offset, chunk.size));
    offset += chunk.size;
  }
  assert(offset == sizeof(long_text) && !*characters_view.send(text, offset).data);
  characters_release.send(text);
  fail_after = 1;
  assert(characters_create.send(Encoding::Bytes, {long_text, sizeof(long_text)}, text) == Status::NoMemory);
  assert(!text && !allocations);
  fail_after = -1;
  return 0;
}
