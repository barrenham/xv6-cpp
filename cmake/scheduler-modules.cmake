function(xv_add_scheduler_interfaces target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/scheduler")
  target_sources(${target} PRIVATE
    FILE_SET scheduler_interfaces TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES "${module_root}/boundary/runtime.cppm"
          "${module_root}/modules/task/internal/api.cppm"
          "${module_root}/modules/platform/internal/api.cppm"
          "${module_root}/modules/queues/internal/api.cppm"
          "${module_root}/modules/queues/ready_queue.cppm"
          "${module_root}/modules/queues/fifo_ready_queue.cppm"
          "${module_root}/modules/queues/policy_ready_queue.cppm")
endfunction()
