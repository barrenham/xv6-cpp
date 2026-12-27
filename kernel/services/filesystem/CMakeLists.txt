include("${PROJECT_SOURCE_DIR}/cmake/fs-modules.cmake")
xv_add_fs_interfaces(kernel)
xv_add_fs_internals(kernel)
target_sources(kernel PRIVATE
  modules/descriptors/table.cpp
  modules/descriptors/kernel_platform.cpp
  modules/descriptors/process_files.cpp
  modules/inode/file_mapping.cpp
  modules/cache/lru_block_cache.cpp
  modules/buffer/page_buffer.cpp
  modules/file/device_registry.cpp
  modules/file/service_resources.cpp
  modules/file/bootstrap_block.cpp
  modules/file/boot_asset.cpp
  modules/file/open_file.cpp
  modules/file/file_operations.cpp
  modules/pipe/pipe.cpp
  modules/pipe/pipe_factory.cpp
  modules/platform/kernel_platform.cpp
  modules/vfs/vfs.cpp
  modules/userfs/userfs.cpp
  modules/userfs/registry.cpp
  modules/userfs/mount_manager.cpp
  modules/resident/backends.cpp
  modules/resident/kpaths.cpp
  modules/vfs/permissions.cpp
  boundary/inode_operations.cpp
  boundary/service.cpp
)
target_sources(kernel PRIVATE FILE_SET resident_kpaths TYPE CXX_MODULES
  FILES modules/resident/kpaths.cppm)
target_link_libraries(kernel PRIVATE
  user_fs_ramfs user_fs_ext3 user_fs_ext4 user_fs_xv6 user_fs_devfs user_fs_procfs)
# Typed resource queries run on long-lived service stacks. Keep each handler's
# own frame bounded; copying complete tables here can permanently grow a stack.
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/file/service_resources.cpp"
  TARGET_DIRECTORY kernel PROPERTIES COMPILE_OPTIONS "-Wframe-larger-than=1024")

target_sources(kernel PRIVATE boundary/route_bindings.cpp)
