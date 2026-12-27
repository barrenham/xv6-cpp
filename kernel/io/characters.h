#pragma once

namespace xv::characters
{
enum class Encoding : unsigned
{
  Bytes, Utf8, Utf16Le, Utf16Be, Utf32Le, Utf32Be, Gb2312, Gbk, Gb18030
};

enum class Status : unsigned
{
  Ok, InvalidEncoding, InvalidSequence, Unrepresentable, NoSpace, NoMemory
};

struct View
{
  const char *data = nullptr;
  unsigned long size = 0;
};

struct Result
{
  Status status = Status::Ok;
  unsigned long size = 0;
};

struct Scalar
{
  Status status = Status::InvalidSequence;
  unsigned value = 0;
  unsigned size = 0;
};

struct Encoded
{
  Status status = Status::Unrepresentable;
  unsigned char bytes[4]{};
  unsigned size = 0;
};

struct String;
using Handle = const String *;
}
