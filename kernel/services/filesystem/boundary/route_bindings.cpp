module;
#include "kernel/io/driver_types.h"
#include "kernel/io/posix_errno.h"
#include "kernel/routing/internal/member_receiver.h"

module xv.fs;
import :resident;

import xv.kernel_services;
import xv.routes;
import xv.memory_routes;
import xv.device_routes;

namespace xv::fs
{
void wire_service_routes()
{
  using namespace xv::routes;
  fs_run_reclaimer.bind(file_cache_reclaimer);
  fs_initialize.bind([] {
    initialize_cache();
    filesystem().initialize_inodes();
    files().initialize();
  });
  xv::routes::fs_can_reclaim_file_objects.bind(can_reclaim_file_objects);
  xv::routes::fs_inode_read_only.bind(inode_read_only);
  xv::routes::fs_executable_image.bind(executable_image);
  xv::routes::fs_inode_read.bind(inode_read);
  xv::routes::fs_inode_status.bind(inode_status);
  xv::routes::fs_inode_set_attributes.bind(inode_set_attributes);
  xv::routes::fs_inode_truncate_for_open.bind(inode_truncate_for_open);
  xv::routes::fs_inode_same.bind(inode_same);
  xv::routes::fs_inode_attributes.bind(inode_attributes);
  xv::routes::fs_create_boot_disk.bind(create_boot_disk);
  xv::routes::fs_create_fs_resources.bind(create_fs_resources);
  xv::routes::fs_create_pipe.bind(create_pipe);
  xv::routes::fs_create_userfs.bind(create_userfs);
  xv::routes::fs_mount_userfs.bind(mount_userfs);
  xv::routes::fs_register_userfs.bind(register_userfs);
  xv::routes::fs_create_process_files.bind(create_process_files);
  xv::routes::fs_destroy_process_files.bind(destroy_process_files);
  xv::routes::fs_inherit_process_files.bind(inherit_process_files);
  xv::routes::fs_close_process_files.bind(close_process_files);
  xv::routes::fs_close_exec_files.bind(close_exec_files);
  xv::routes::fs_inspect_process_files.bind(inspect_process_files);
  xv::routes::fs_create_fd_pins.bind(create_fd_pins);
  xv::routes::fs_destroy_fd_pins.bind(destroy_fd_pins);
  xv::routes::fs_pin_fd.bind(pin_fd);
  xv::routes::fs_clear_fd_pins.bind(clear_fd_pins);
  xv::routes::fs_retain_fd.bind(retain_fd);
  xv::routes::fs_install_fd.bind(install_fd);
  xv::routes::fs_take_fd.bind(take_fd);
  xv::routes::fs_close_fd.bind(close_fd);
  xv::routes::fs_duplicate_fd.bind(duplicate_fd);
  xv::routes::fs_get_fd_flags.bind(get_fd_flags);
  xv::routes::fs_set_fd_flags.bind(set_fd_flags);
  xv::routes::fs_retain_working_directory.bind(retain_working_directory);
  xv::routes::fs_set_working_directory.bind(set_working_directory);
  xv::routes::fs_file_allocate.bind(xv::routes::member_receiver<&OpenFileTable::allocate, &files>);
  xv::routes::fs_file_bind_endpoint.bind(xv::routes::member_receiver<&OpenFileTable::bind_endpoint, &files>);
  xv::routes::fs_file_bind_inode.bind(xv::routes::member_receiver<&OpenFileTable::bind_inode, &files>);
  xv::routes::fs_file_bind_network_socket.bind(xv::routes::member_receiver<&OpenFileTable::bind_network_socket, &files>);
  xv::routes::fs_file_bind_ipc_object.bind(xv::routes::member_receiver<&OpenFileTable::bind_ipc_object, &files>);
  xv::routes::fs_file_exchange_nonblocking.bind(xv::routes::member_receiver<&OpenFileTable::exchange_nonblocking, &files>);
  xv::routes::fs_file_fcntl.bind(xv::routes::member_receiver<&OpenFileTable::fcntl, &files>);
  xv::routes::fs_file_getdents64.bind(xv::routes::member_receiver<&OpenFileTable::getdents64, &files>);
  xv::routes::fs_file_ioctl.bind(xv::routes::member_receiver<&OpenFileTable::ioctl, &files>);
  xv::routes::fs_file_map_file.bind(xv::routes::member_receiver<&OpenFileTable::map_file, &files>);
  xv::routes::fs_file_network_socket.bind(xv::routes::member_receiver<&OpenFileTable::network_socket, &files>);
  xv::routes::fs_file_object.bind(xv::routes::member_receiver<&OpenFileTable::object, &files>);
  xv::routes::fs_file_poll.bind(xv::routes::member_receiver<&OpenFileTable::poll, &files>);
  xv::routes::fs_file_read.bind(xv::routes::member_receiver<&OpenFileTable::read, &files>);
  xv::routes::fs_file_release.bind(xv::routes::member_receiver<&OpenFileTable::release, &files>);
  xv::routes::fs_file_resize.bind(xv::routes::member_receiver<&OpenFileTable::resize, &files>);
  xv::routes::fs_file_retain.bind(xv::routes::member_receiver<&OpenFileTable::retain, &files>);
  xv::routes::fs_file_seek.bind(xv::routes::member_receiver<&OpenFileTable::seek, &files>);
  xv::routes::fs_file_stat.bind(xv::routes::member_receiver<&OpenFileTable::stat, &files>);
  xv::routes::fs_file_sync.bind(xv::routes::member_receiver<&OpenFileTable::sync, &files>);
  xv::routes::fs_file_write.bind(xv::routes::member_receiver<&OpenFileTable::write, &files>);
  xv::routes::fs_vfs_allowed.bind(xv::routes::member_receiver<&VirtualFileSystem::allowed, &filesystem>);
  xv::routes::fs_vfs_create.bind(xv::routes::member_receiver<&VirtualFileSystem::create, &filesystem>);
  xv::routes::fs_vfs_link.bind(xv::routes::member_receiver<&VirtualFileSystem::link, &filesystem>);
  xv::routes::fs_vfs_lock.bind(xv::routes::member_receiver<&VirtualFileSystem::lock, &filesystem>);
  xv::routes::fs_vfs_lookup.bind(xv::routes::member_receiver<&VirtualFileSystem::lookup, &filesystem>);
  xv::routes::fs_vfs_mounts.bind(xv::routes::member_receiver<&VirtualFileSystem::mounts, &filesystem>);
  xv::routes::fs_vfs_read.bind(xv::routes::member_receiver<&VirtualFileSystem::read, &filesystem>);
  xv::routes::fs_vfs_rename.bind(xv::routes::member_receiver<&VirtualFileSystem::rename, &filesystem>);
  xv::routes::fs_vfs_symlink.bind(xv::routes::member_receiver<&VirtualFileSystem::symlink, &filesystem>);
  xv::routes::fs_vfs_synchronize_services.bind(xv::routes::member_receiver<&VirtualFileSystem::synchronize_services, &filesystem>);
  xv::routes::fs_vfs_unlink.bind(xv::routes::member_receiver<&VirtualFileSystem::unlink, &filesystem>);
  xv::routes::fs_vfs_unlock.bind(xv::routes::member_receiver<&VirtualFileSystem::unlock, &filesystem>);
  xv::routes::fs_vfs_unlock_release.bind(xv::routes::member_receiver<&VirtualFileSystem::unlock_release, &filesystem>);
  xv::routes::fs_vfs_unmount.bind(xv::routes::member_receiver<&VirtualFileSystem::unmount, &filesystem>);
  xv::routes::fs_file_nonblocking.bind(xv::routes::member_receiver<&File::nonblocking>);
  xv::routes::fs_file_release_message.bind(xv::routes::member_receiver<&OpenFileTable::release_message, &files>);
  xv::routes::fs_file_retain_message.bind(xv::routes::member_receiver<&OpenFileTable::retain_message, &files>);
  xv::routes::fs_file_external_references.bind(xv::routes::member_receiver<&OpenFileTable::external_references, &files>);
  xv::routes::fs_vfs_release.bind(xv::routes::member_receiver<&VirtualFileSystem::release, &filesystem>);
  xv::routes::fs_vfs_lookup_checked.bind(xv::routes::member_receiver<&VirtualFileSystem::lookup_checked, &filesystem>);
  xv::routes::fs_vfs_lookup_parent_checked.bind(xv::routes::member_receiver<&VirtualFileSystem::lookup_parent_checked, &filesystem>);
  xv::routes::fs_inode_kind.bind(xv::routes::member_receiver<&Inode::kind>);
  xv::routes::fs_inode_uid.bind(xv::routes::member_receiver<&Inode::uid>);
  xv::routes::fs_inode_gid.bind(xv::routes::member_receiver<&Inode::gid>);
  xv::routes::fs_inode_mode.bind(xv::routes::member_receiver<&Inode::mode>);
  xv::routes::fs_buffer_append.bind(xv::routes::member_receiver<&PageBuffer::append>);
  xv::routes::fs_mapping_backing.bind(xv::routes::member_receiver<&FileMapping::backing>);
  xv::routes::fs_mapping_release.bind(xv::routes::member_receiver<&FileMapping::release>);
  xv::routes::fs_reclaim_pages.bind(reclaim_file_pages);
  xv::routes::fs_reclaim_pages_slow.bind(reclaim_file_pages_slow);
  xv::routes::start_file_reclaimer.bind(start_file_cache_reclaimer);
  xv::routes::initialize_devices.bind(initialize_device_registry);
  xv::routes::root_storage_available.bind(set_userfs_root_storage);
  xv::routes::publish_character.bind([](const char *name, unsigned major, unsigned minor,
                             xv::drivers::CharacterDevice &device, unsigned mode) {
    devices().attach(name, major, minor, device, mode);
  });
  xv::routes::publish_dynamic_character.bind([](const char *name, unsigned major, unsigned minor,
                                     unsigned mode, xv::drivers::CharacterDevice &device) {
    return devices().attach_dynamic_character(name, major, minor, mode, device);
  });
  xv::routes::mount_managed.bind([](const char *type, const char *path, const char *source, const char *options) {
    bool managed = managed_mounts_available();
    if (!managed && (!source || !*source) && (!options || !*options) &&
        mount_registered_userfs(type, path) == 0)
      return 0;
    const int builtin = mount_builtin_backend(type, path, source, options);
    if (builtin != -ENODEV)
      return builtin;
    if (managed)
      return request_managed_mount(type, path, source, options);
    return -EINVAL;
  });
}
}
