#pragma once

namespace xv::fs
{
// Service references carry identity without exposing filesystem storage.
class File;
class FilePins;
class ProcessFiles;
class Inode;
class FileMapping;
class PageBuffer;

enum class FileKind : unsigned
{
  Unknown,
  Node,
  Pipe,
  Terminal,
  Socket
};

struct FileInfo
{
  unsigned long identity = 0;
  unsigned flags = 0;
  FileKind kind = FileKind::Unknown;
  short type = 0;
  unsigned device = 0;
  unsigned inode = 0;
  unsigned long position = 0;
};

struct InodeAttributes
{
  short kind;
  unsigned uid, gid, mode;
  bool read_only;
};

struct ExecutableImage
{
  const void *bytes = nullptr;
  unsigned long length = 0;
  const char *name = nullptr;
};
}
