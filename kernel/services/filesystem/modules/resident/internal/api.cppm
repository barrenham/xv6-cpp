module xv.fs:resident;

namespace xv::fs
{
void *allocate_backend_memory(unsigned bytes);
void release_backend_memory(void *memory);
int mount_builtin_backend(const char *type, const char *path,
                          const char *source, const char *options);
}
