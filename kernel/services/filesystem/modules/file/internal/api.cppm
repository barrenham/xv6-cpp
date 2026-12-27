module;
#include "kernel/io/driver_types.h"
#include "kernel/io/characters.h"
#include "kernel/io/internet_socket.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/io/fs_resources.h"
#include "kernel/core/support/param.h"
#include "kernel/io/volume.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"

export module xv.fs:file;
export import :inode_api;
export import xv.io;

export namespace xv::fs
{
class Pipe;
class OpenFileTable;
struct OpenFilePage;
extern "C++"
{
class File final
{
public:

  constexpr File() = default;
  bool nonblocking() const;
  File(const File &) = delete;
  File &operator=(const File &) = delete;

private:

  friend class OpenFileTable;
  static constexpr unsigned BackendBytes = 128;
  int ref = 0;
  unsigned message_refs_ = 0;
  unsigned status_flags_ = 0;
  bool ready_ = false;
  FileInfo identity_;
  bool readable = false;
  bool writable = false;
  OpenFilePage *page_ = nullptr;
  xv::io::IoObject *backend_ = nullptr;
  xv::io::InternetSocket *network_socket_ = nullptr;
  alignas(16) unsigned char backend_storage_[BackendBytes]{};
};
}

class OpenFileTable final
{
public:

  constexpr OpenFileTable() = default;
  void initialize();
  File *allocate();
  File *retain(File *file);
  void release(File *file);
  File *retain_message(File *file);
  void release_message(File *file);
  unsigned external_references(File *file);
  bool bind_inode(File &file, Inode &node, bool readable, bool writable,
                  bool nonblocking = false, bool append = false);
  void bind_pipe(File &file, Pipe &pipe, bool writable);
  void bind_endpoint(File &file, xv::drivers::CharacterDevice &endpoint);
  void bind_object(File &file, xv::io::IoObject &object, bool nonblocking = false,
                   bool readable = true, bool writable = true);
  void bind_ipc_object(File &, xv::io::IoObject &, bool nonblocking, bool readable, bool writable);
  void bind_network_socket(File &file, xv::io::InternetSocket &socket, bool nonblocking);
  xv::io::InternetSocket *network_socket(File *file) const;
  xv::io::IoObject *object(File *file) const;
  bool describe(File *file, FileInfo &result) const;
  int read(File *file, unsigned long address, int count);
  int write(File *file, unsigned long address, int count);
  int stat(File *file, unsigned long address);
  int getdents64(File *file, unsigned long address, int count);
  long seek(File *file, long offset, int origin);
  int resize(File *file, unsigned size);
  int sync(File *file);
  int map_file(File *, unsigned long offset, unsigned pages, bool shared, bool writing,
               FileMapping *&, unsigned &maximum_protection);
  int ioctl(File *file, unsigned request, unsigned long argument);
  bool exchange_nonblocking(File *file, bool value);
  int fcntl(File *file, int command, unsigned flags);
  unsigned poll(File *file, xv::sync::PollTable *table = nullptr);

private:

  struct ReleaseFlow;
  struct BindInodeFlow;

  void configure(File &file, xv::io::IoObject &object, bool readable, bool writable,
                 bool nonblocking, FileKind kind, const Inode *node = nullptr);
  File *allocate_locked();
  void recycle(File &file);
  xv::sync::SpinLock lock_;
  OpenFilePage *pages_ = nullptr;
  unsigned long next_identity_ = 1;
};

OpenFileTable &files();

class DeviceRegistry final
{
public:

  constexpr DeviceRegistry() = default;
  DeviceRegistry(const DeviceRegistry &) = delete;
  DeviceRegistry &operator=(const DeviceRegistry &) = delete;

  struct Entry
  {
    xv::characters::Handle name = nullptr;
    unsigned major = 0;
    unsigned minor = 0;
    xv::drivers::CharacterDevice *device = nullptr;
    unsigned mode = 0666;
  };

  void attach(unsigned major, xv::drivers::CharacterDevice &device);
  void attach(const char *name, unsigned major, unsigned minor,
              xv::drivers::CharacterDevice &device, unsigned mode = 0666);
  xv::drivers::CharacterDevice *get(int major, int minor = 0) const;
  bool attach_dynamic_character(const char *name, unsigned major, unsigned minor,
                                unsigned mode, xv::drivers::CharacterDevice &device);

  unsigned
  count() const {
    return __atomic_load_n(&count_, __ATOMIC_ACQUIRE);
  }

  const Entry &entry(unsigned index) const;

  void
  seal() {
    sealed_ = true;
  }

private:

  struct AttachFlow;

  struct EntryPage
  {
    static constexpr unsigned Capacity = 32;
    Entry entries[Capacity]{};
    EntryPage *next = nullptr;
  };

  Entry *append_slot(unsigned index);
  EntryPage first_page_;
  EntryPage *last_page_ = &first_page_;
  unsigned count_ = 0;
  bool sealed_ = false;
};

DeviceRegistry &devices();
void initialize_device_registry();
File *create_fs_resources();
File *open_boot_asset(unsigned long request_address);
xv::drivers::CharacterDevice *open_registered_device(Inode *node, bool nonblocking);
bool open_registered_block(Inode *node, bool writable, xv::volume::Info &info);
bool create_pipe(File **read_end, File **write_end);
void initialize_userfs_plugins();
void set_userfs_root_storage(unsigned long storage);
// Bootstrap capability: no path lookup and no dependency on a mounted FS.
File *create_boot_disk(unsigned index);
int open_storage(const char *source, File *&file);
void initialize_mount_manager();
File *create_mount_manager();
int request_managed_mount(const char *type, const char *path,
                          const char *source = nullptr, const char *options = nullptr);
bool managed_mounts_available();
File *create_userfs();
File *register_userfs(const xv::userfs::Registration &);
int mount_registered_userfs(const char *type, const char *path);
bool userfs_provider(unsigned index, xv::userfs::ProviderInfo &);
bool userfs_type(unsigned index, char *name);
bool mount_userfs(File &endpoint, const char *path);
int query_resident_resources(File &, xv::fsservice::Query &);
int transfer_resident_disk(File &, unsigned long offset, void *, unsigned, bool writing);
} // namespace xv::fs
