module;
#include "kernel/io/characters.h"

module xv.characters:storage;

namespace xv::characters::storage
{
Status create(Encoding, View, Handle &);
Status join(const View *, unsigned, Handle &);
Status copy_bytes(const char *, unsigned long, Handle &);
Handle retain(Handle);
void release(Handle);
unsigned long size(Handle);
View view(Handle, unsigned long);
Result transcode(Encoding, View, Encoding, char *, unsigned long);
}
