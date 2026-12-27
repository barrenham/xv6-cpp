include("${PROJECT_SOURCE_DIR}/cmake/scheduler-modules.cmake")
xv_add_scheduler_interfaces(kernel)
target_sources(kernel PRIVATE
  FILE_SET scheduler_internals TYPE CXX_MODULES
  FILES modules/policies/internal/api.cppm modules/policies/cfs.cppm modules/policies/round_robin.cppm
        modules/policies/mlfq.cppm modules/runtime/internal/api.cppm)

target_sources(kernel PRIVATE
  internal/assembly.cpp
  modules/platform/platform.cpp
  modules/task/task.cpp
  modules/queues/policy_ready_queue.cpp
  modules/queues/fifo_ready_queue.cpp
  modules/runtime/scheduler_runtime.cpp
)

set(XV_SCHEDULER "cfs" CACHE STRING "Boot scheduler: cfs, round-robin or mlfq (fair aliases cfs)")
set_property(CACHE XV_SCHEDULER PROPERTY STRINGS cfs mlfq round-robin fair)
if(XV_SCHEDULER STREQUAL "cfs" OR XV_SCHEDULER STREQUAL "fair")
  target_compile_definitions(kernel PRIVATE XV_DEFAULT_SCHEDULER=0)
elseif(XV_SCHEDULER STREQUAL "round-robin")
  target_compile_definitions(kernel PRIVATE XV_DEFAULT_SCHEDULER=1)
elseif(XV_SCHEDULER STREQUAL "mlfq")
  target_compile_definitions(kernel PRIVATE XV_DEFAULT_SCHEDULER=2)
else()
  message(FATAL_ERROR "XV_SCHEDULER must be cfs, round-robin or mlfq (fair aliases cfs)")
endif()
