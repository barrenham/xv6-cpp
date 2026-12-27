function(xv_add_fs_interfaces target)
  xv_add_virtual_pool_modules(${target})
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/filesystem")
  target_sources(${target} PRIVATE
    FILE_SET fs_interfaces TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES
      "${module_root}/boundary/fs.cppm"
      "${module_root}/boundary/cache_contract.cppm"
      "${module_root}/modules/inode/internal/api.cppm"
      "${module_root}/modules/inode/inode.cppm"
      "${module_root}/modules/inode/filesystem.cppm"
      "${module_root}/modules/inode/file_mapping.cppm"
      "${module_root}/modules/buffer/internal/api.cppm"
      "${module_root}/modules/vfs/internal/api.cppm"
      "${module_root}/modules/file/internal/api.cppm"
      "${module_root}/modules/descriptors/internal/api.cppm"
      "${module_root}/modules/descriptors/table.cppm"
      "${module_root}/modules/descriptors/platform.cppm"
      "${module_root}/modules/descriptors/process_files.cppm"
  )
  set_property(TARGET ${target} PROPERTY CXX_SCAN_FOR_MODULES ON)
endfunction()

function(xv_add_fs_internals target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/filesystem")
  set(all_modules
      modules/cache/internal/api.cppm modules/cache/lru_block_cache.cppm
      modules/userfs/internal/api.cppm modules/resident/internal/api.cppm modules/file/file_operations.cppm
      modules/buffer/flow.cppm modules/file/flow.cppm modules/file/inode_backend_flow.cppm modules/cache/flow.cppm
      modules/vfs/path_flow.cppm modules/vfs/mount_flow.cppm
      modules/pipe/internal/api.cppm modules/pipe/flow.cppm modules/platform/internal/api.cppm)
  set(module_files)
  foreach(module IN LISTS all_modules)
    list(APPEND module_files "${module_root}/${module}")
  endforeach()
  target_sources(${target} PRIVATE
    FILE_SET fs_internals TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES
      ${module_files}
  )
  set_property(TARGET ${target} PROPERTY CXX_SCAN_FOR_MODULES ON)
endfunction()
