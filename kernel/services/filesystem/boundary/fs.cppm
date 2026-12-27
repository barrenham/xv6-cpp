module;
#include "kernel/io/filesystem_types.h"
export module xv.fs;
export import :cache;
export import :inode_api;
export import :vfs;
export import :file;
export import :descriptors_api;

export namespace xv::fs
{
void wire_service_routes();
// File graph reclamation may close inodes and issue FS RPCs.
bool can_reclaim_file_objects();
bool inode_read_only(Inode &);
InodeAttributes inode_attributes(Inode &);
bool inode_same(Inode &, Inode &);
bool inode_truncate_for_open(Inode &);
bool inode_set_attributes(Inode &, unsigned uid, unsigned gid, unsigned mode);
int inode_status(Inode &, Stat *);
int inode_read(Inode &, int user, unsigned long destination, unsigned offset, unsigned count);
ExecutableImage executable_image(File *);
}
