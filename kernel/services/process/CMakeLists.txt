include("${PROJECT_SOURCE_DIR}/cmake/process-modules.cmake")
xv_add_process_interfaces(kernel)
xv_add_process_internals(kernel)

xv_add_process_implementation_partitions(kernel
  modules/address_space/internal/mapping_sync.cpp
  modules/arch/internal/cpu.cpp
  modules/arch/internal/cpu_affinity.cpp
  modules/arch/internal/execution.cpp
  modules/arch/internal/first_return.cpp
  modules/exec/internal/elf_loader.cpp
  modules/lifecycle/internal/process.cpp
  modules/lifecycle/internal/threads.cpp
  modules/manager/internal/assembly.cpp
  modules/manager/families/process_families_manager.cpp
  modules/manager/families/wait_child.cpp
  modules/manager/files/file_pins.cpp
  modules/manager/groups/group_operations.cpp
  modules/manager/groups/kernel_platform.cpp
  modules/manager/groups/process_groups.cpp
  modules/manager/groups/terminal_control.cpp
  modules/manager/internal/process_manager.cpp
  modules/manager/storage/kernel_platform.cpp
  modules/manager/storage/paged_process_store.cpp
  modules/manager/storage/process_store.cpp
  modules/manager/threads/thread_operations.cpp
  modules/manager/wait/poll_wait.cpp
  modules/manager/wait/sleep.cpp
  modules/manager/wait/wait_channels.cpp
  modules/manager/wait/word_wait.cpp
  modules/signals/internal/process_signals.cpp
  modules/manager/signals/signal_delivery.cpp
  modules/signals/internal/user_signals.cpp)

target_sources(kernel PRIVATE
  boundary/service.cpp
  boundary/files.cpp
  modules/arch/internal/swtch.S
)

target_sources(kernel PRIVATE boundary/route_bindings.cpp)
