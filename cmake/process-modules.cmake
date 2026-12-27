include("${CMAKE_CURRENT_LIST_DIR}/routing-modules.cmake")

function(xv_add_process_exec_interfaces target)
  xv_add_bus_interfaces(${target})
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/process")
  target_sources(${target} PRIVATE
    FILE_SET process_exec_interfaces TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES "${module_root}/boundary/process.cppm"
          "${module_root}/modules/exec/internal/api.cppm"
          "${module_root}/modules/exec/snapshot.cppm")
  set_property(TARGET ${target} PROPERTY CXX_SCAN_FOR_MODULES ON)
endfunction()

function(xv_add_process_identity target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/process")
  target_sources(${target} PRIVATE
    FILE_SET process_identity TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES "${module_root}/modules/manager/groups/process_membership.cppm")
endfunction()

function(xv_add_process_group_internals target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/process")
  target_sources(${target} PRIVATE
    FILE_SET process_group_internals TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES "${module_root}/modules/manager/groups/process_groups.cppm"
          "${module_root}/modules/manager/groups/platform.cppm")
endfunction()

function(xv_add_process_interfaces target)
  xv_add_message_router(${target})
  xv_add_process_exec_interfaces(${target})
  xv_add_address_space_interface(${target})
  xv_add_process_identity(${target})
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/process")
  target_sources(${target} PRIVATE
    FILE_SET process_interfaces TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES
      "${module_root}/boundary/api.cppm"
      "${module_root}/boundary/task_tokens.cppm"
      "${module_root}/modules/manager/files/task_files.cppm"
      "${module_root}/modules/manager/threads/thread_records.cppm"
      "${module_root}/modules/manager/internal/api.cppm"
      "${module_root}/modules/manager/records/records.cppm"
      "${module_root}/modules/manager/records/owner.cppm"
      "${module_root}/modules/manager/records/bindings.cppm"
      "${module_root}/modules/manager/records/execution.cppm"
      "${module_root}/modules/manager/records/exec.cppm"
      "${module_root}/modules/manager/records/signals.cppm"
      "${module_root}/modules/credentials/internal/api.cppm"
      "${module_root}/modules/credentials/policy.cppm"
      "${module_root}/boundary/poll_wait.cppm"
      "${module_root}/boundary/poll_entry.cppm"
      "${module_root}/modules/arch/registers.cppm"
      "${module_root}/modules/arch/internal/api.cppm"
      "${module_root}/modules/address_space/internal/api.cppm"
      "${module_root}/modules/lifecycle/internal/api.cppm"
      "${module_root}/modules/lifecycle/descriptor.cppm"
      "${module_root}/modules/signals/internal/api.cppm"
      "${module_root}/modules/signals/pending.cppm"
      "${module_root}/boundary/scheduler_requests.cppm"
  )
  xv_add_process_implementation_partitions(${target} modules/manager/records/access.cpp)
  set_property(TARGET ${target} PROPERTY CXX_SCAN_FOR_MODULES ON)
endfunction()

function(xv_add_process_core_modules target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/process")
  target_sources(${target} PRIVATE
    FILE_SET process_core_modules TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES
      "${module_root}/modules/manager/wait/wait_channels.cppm"
      "${module_root}/modules/manager/wait/wait_records.cppm"
      "${module_root}/modules/arch/cpu.cppm"
      "${module_root}/modules/manager/families/family_record.cppm"
      "${module_root}/modules/manager/storage/process_store.cppm"
      "${module_root}/modules/manager/storage/paged_process_store.cppm"
      "${module_root}/modules/manager/storage/platform.cppm"
  )
endfunction()

function(xv_add_process_internals target)
  xv_add_process_core_modules(${target})
  xv_add_process_group_internals(${target})
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/process")
  target_sources(${target} PRIVATE
    FILE_SET process_internals TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES
      "${module_root}/modules/manager/families/process_families_manager.cppm"
      "${module_root}/modules/manager/process_manager.cppm"
      "${module_root}/modules/exec/elf_format.cppm"
      "${module_root}/modules/exec/elf_loader.cppm"
  )
endfunction()

function(xv_add_process_implementation_partitions target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/process")
  set(sources)
  foreach(path IN LISTS ARGN)
    list(APPEND sources "${module_root}/${path}")
  endforeach()
  target_sources(${target} PRIVATE
    FILE_SET process_implementations TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES ${sources})
endfunction()
