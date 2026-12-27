cmake_minimum_required(VERSION 3.28)
project(xv_mkfs_host LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
# Keep output paths valid when CMake resets a native compiler cache during upgrades.
get_filename_component(default_output_dir "${CMAKE_BINARY_DIR}/.." ABSOLUTE)
set(XV_OUTPUT_DIR "${default_output_dir}" CACHE PATH "Native tool output directory")
add_executable(mkfs ../main.cpp)
target_compile_features(mkfs PRIVATE cxx_std_20)
target_compile_options(mkfs PRIVATE -O2 -Wall -Wextra -Werror)
target_include_directories(mkfs PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set_target_properties(mkfs PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

# Native contract tests use the same allocator/service sources as the kernel.
find_package(Threads REQUIRED)
set(XV_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
add_executable(fbterm_contract "${XV_ROOT}/tests/fbterm_contract.cpp")
target_include_directories(fbterm_contract PRIVATE "${XV_ROOT}")
target_compile_features(fbterm_contract PRIVATE cxx_std_20)
target_compile_options(fbterm_contract PRIVATE -O1 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(fbterm_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
add_executable(allocator_contract
  "${XV_ROOT}/tests/allocator_contract.cpp"
  "${XV_ROOT}/tests/allocator_test_platform.cpp"
  "${XV_ROOT}/kernel/core/memory/layout/virtual_address_pool.cpp"
  "${XV_ROOT}/kernel/core/memory/paging/sv39_page_table.cpp"
  "${XV_ROOT}/kernel/core/memory/boot/boot_memory.cpp"
  "${XV_ROOT}/kernel/core/memory/slab/slab_cache.cpp"
  "${XV_ROOT}/kernel/core/memory/slab/slab_service.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/allocator_service.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/buddy/buddy_page_allocator.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/freelist/freelist_page_allocator.cpp")
target_include_directories(allocator_contract PRIVATE "${XV_ROOT}")
target_compile_features(allocator_contract PRIVATE cxx_std_20)
target_compile_options(allocator_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(allocator_contract PRIVATE Threads::Threads)
set_target_properties(allocator_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

include("${XV_ROOT}/cmake/memory-modules.cmake")
include("${XV_ROOT}/cmake/routing-modules.cmake")
xv_add_memory_modules(allocator_contract)

include("${XV_ROOT}/cmake/sync-modules.cmake")
xv_add_sync_modules(allocator_contract)
target_sources(allocator_contract PRIVATE
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp")

add_executable(sync_contract
  "${XV_ROOT}/tests/sync_contract.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp")
target_compile_features(sync_contract PRIVATE cxx_std_20)
target_compile_options(sync_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(sync_contract PRIVATE Threads::Threads)
set_target_properties(sync_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(sync_contract)

include("${XV_ROOT}/cmake/driver-modules.cmake")
add_executable(print_contract
  "${XV_ROOT}/tests/print_contract.cpp"
  "${XV_ROOT}/tests/print_console.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/support/printk.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp")
target_sources(print_contract PRIVATE FILE_SET print_interface TYPE CXX_MODULES
  BASE_DIRS "${XV_ROOT}/kernel/core/support" FILES "${XV_ROOT}/kernel/core/support/print.cppm")
xv_add_sync_modules(print_contract)
xv_add_driver_interfaces(print_contract)
xv_add_bus_interfaces(print_contract)
target_compile_features(print_contract PRIVATE cxx_std_20)
target_compile_options(print_contract PRIVATE -O2 -Wall -Wextra -Werror -Wno-sign-compare -fno-rtti -fno-exceptions)
target_link_libraries(print_contract PRIVATE Threads::Threads)
set_target_properties(print_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
add_executable(driver_contract
  "${XV_ROOT}/tests/driver_contract.cpp"
  "${XV_ROOT}/tests/driver_test_platform.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp"
  "${XV_ROOT}/drivers/backends/serial/device.cpp"
  "${XV_ROOT}/kernel/drivers/modules/tty/core/tty.cpp"
  "${XV_ROOT}/kernel/drivers/modules/tty/pty/pty.cpp"
  "${XV_ROOT}/drivers/backends/e1000/device.cpp"
  "${XV_ROOT}/kernel/drivers/modules/tty/ldisc/n_tty.cpp"
  "${XV_ROOT}/drivers/backends/entropy/device.cpp"
  "${XV_ROOT}/drivers/backends/gpu/device.cpp"
  "${XV_ROOT}/drivers/backends/input/device.cpp")
target_include_directories(driver_contract PRIVATE "${XV_ROOT}")
set(XV_DISPLAY_WIDTH 1280 CACHE STRING "Framebuffer width for GPU contracts")
set(XV_DISPLAY_HEIGHT 800 CACHE STRING "Framebuffer height for GPU contracts")
target_compile_definitions(driver_contract PRIVATE XV_DISPLAY_WIDTH=${XV_DISPLAY_WIDTH} XV_DISPLAY_HEIGHT=${XV_DISPLAY_HEIGHT})
target_compile_features(driver_contract PRIVATE cxx_std_20)
target_compile_options(driver_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(driver_contract PRIVATE Threads::Threads)
set_target_properties(driver_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(driver_contract)
xv_add_driver_modules(driver_contract)
include("${XV_ROOT}/cmake/interrupt-modules.cmake")
xv_add_interrupt_modules(driver_contract)
target_compile_definitions(driver_contract PRIVATE XV_INTERRUPT_CONTRACT_TEST)

target_sources(driver_contract PRIVATE FILE_SET driver_contract_internals TYPE CXX_MODULES
  BASE_DIRS "${XV_ROOT}" FILES "${XV_ROOT}/kernel/drivers/modules/tty/pty/pty.cppm"
    "${XV_ROOT}/drivers/backends/e1000/device.cppm")

include("${XV_ROOT}/cmake/process-modules.cmake")
include("${XV_ROOT}/cmake/scheduler-modules.cmake")
add_executable(process_contract
  "${XV_ROOT}/tests/process_contract.cpp"
  "${XV_ROOT}/tests/process_test_platform.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/descriptors/table.cpp")
target_include_directories(process_contract PRIVATE "${XV_ROOT}")
target_compile_features(process_contract PRIVATE cxx_std_20)
target_compile_options(process_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
set_target_properties(process_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(process_contract)
xv_add_process_interfaces(process_contract)
target_sources(process_contract PRIVATE
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp")
target_link_libraries(process_contract PRIVATE Threads::Threads)

include("${XV_ROOT}/cmake/fs-modules.cmake")
xv_add_driver_interfaces(process_contract)
xv_add_fs_interfaces(process_contract)

add_executable(fs_contract
  "${XV_ROOT}/tests/fs_contract.cpp"
  "${XV_ROOT}/tests/characters_contract.cpp"
  "${XV_ROOT}/tests/fs_test_platform.cpp"
  "${XV_ROOT}/tests/fs_user_backend.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/inode/file_mapping.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/buffer/page_buffer.cpp"
  "${XV_ROOT}/tests/fs_driver_platform.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/userfs/userfs.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/userfs/registry.cpp"
  "${XV_ROOT}/kernel/plugins/modules/registry/plugins.cpp"
  "${XV_ROOT}/kernel/plugins/internal/assembly.cpp"
  "${XV_ROOT}/kernel/routing/modules/events/events.cpp"
  "${XV_ROOT}/kernel/core/support/string.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/vfs/permissions.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/vfs/vfs.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/file/device_registry.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/cache/lru_block_cache.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/file/open_file.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/file/file_operations.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/pipe/pipe.cpp"
  "${XV_ROOT}/kernel/services/filesystem/modules/pipe/pipe_factory.cpp")
target_include_directories(fs_contract PRIVATE "${XV_ROOT}")
set_source_files_properties("${XV_ROOT}/tests/characters_contract.cpp"
  TARGET_DIRECTORY fs_contract PROPERTIES COMPILE_OPTIONS "-UNDEBUG")
target_compile_features(fs_contract PRIVATE cxx_std_20)
target_compile_options(fs_contract PRIVATE -O2 -Wall -Wextra -Werror -Wno-sign-compare -fno-rtti -fno-exceptions)
target_link_libraries(fs_contract PRIVATE Threads::Threads user_fs_ramfs)
set_target_properties(fs_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(fs_contract)
xv_add_driver_interfaces(fs_contract)
xv_add_fs_interfaces(fs_contract)
xv_add_fs_internals(fs_contract)
xv_add_route_interfaces(fs_contract)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
include("${XV_ROOT}/cmake/characters-modules.cmake")
include("${XV_ROOT}/cmake/charset-tables.cmake")
xv_add_character_service(fs_contract)
xv_add_charset_codecs(fs_contract)
target_sources(fs_contract PRIVATE FILE_SET character_contract_routes TYPE CXX_MODULES
  BASE_DIRS "${XV_ROOT}/kernel"
  FILES "${XV_ROOT}/kernel/routing/boundary/contracts/memory_routes.cppm")
target_sources(fs_contract PRIVATE FILE_SET plugin_modules TYPE CXX_MODULES
  BASE_DIRS "${XV_ROOT}/kernel"
  FILES
    "${XV_ROOT}/kernel/plugins/boundary/plugins.cppm"
    "${XV_ROOT}/kernel/plugins/internal/assembly.cppm"
    "${XV_ROOT}/kernel/routing/modules/events/events.cppm"
    "${XV_ROOT}/kernel/routing/boundary/contracts/plugin_routes.cppm")

include("${XV_ROOT}/cmake/trap-modules.cmake")
include("${XV_ROOT}/cmake/timer-modules.cmake")
add_executable(trap_contract
  "${XV_ROOT}/tests/trap_contract.cpp"
  "${XV_ROOT}/tests/trap_test_platform.cpp"
  "${XV_ROOT}/tests/timer_test_platform.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp"
  "${XV_ROOT}/kernel/traps/modules/arch/riscv/entry.cpp"
  "${XV_ROOT}/kernel/traps/modules/dispatch/trap_dispatcher.cpp"
  "${XV_ROOT}/kernel/traps/modules/controller/trap_controller.cpp"
  "${XV_ROOT}/kernel/services/timer/modules/clock/tick_clock.cpp"
  "${XV_ROOT}/kernel/services/timer/internal/assembly.cpp"
  "${XV_ROOT}/kernel/traps/modules/handlers/system_call.cpp"
  "${XV_ROOT}/kernel/traps/modules/handlers/external_interrupt.cpp"
  "${XV_ROOT}/kernel/traps/modules/handlers/timer_interrupt.cpp"
  "${XV_ROOT}/kernel/traps/modules/handlers/page_fault.cpp"
  "${XV_ROOT}/kernel/traps/boundary/service.cpp")
target_include_directories(trap_contract PRIVATE "${XV_ROOT}")
target_compile_features(trap_contract PRIVATE cxx_std_20)
target_compile_options(trap_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(trap_contract PRIVATE Threads::Threads)
set_target_properties(trap_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(trap_contract)
xv_add_trap_modules(trap_contract)
xv_add_timer_modules(trap_contract)
xv_add_bus_interfaces(trap_contract)

include("${XV_ROOT}/cmake/runtime-modules.cmake")
add_executable(runtime_contract
  "${XV_ROOT}/tests/runtime_contract.cpp"
  "${XV_ROOT}/kernel/core/support/string.cpp")
target_include_directories(runtime_contract PRIVATE "${XV_ROOT}")
target_compile_features(runtime_contract PRIVATE cxx_std_20)
target_compile_options(runtime_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-builtin)
set_target_properties(runtime_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_runtime_module(runtime_contract)
xv_add_runtime_module(fs_contract)

add_executable(process_storage_contract
  "${XV_ROOT}/tests/process_storage_contract.cpp"
  "${XV_ROOT}/tests/process_storage_checks.cpp"
  "${XV_ROOT}/tests/process_storage_test_platform.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/tests/scheduler_test_platform.cpp"
  "${XV_ROOT}/kernel/services/scheduler/modules/task/task.cpp"
  "${XV_ROOT}/kernel/services/scheduler/modules/queues/fifo_ready_queue.cpp"
  "${XV_ROOT}/kernel/services/scheduler/modules/queues/policy_ready_queue.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp")
xv_add_process_implementation_partitions(process_storage_contract
  modules/arch/cpu_affinity.cpp
  modules/manager/storage/paged_process_store.cpp
  modules/manager/storage/process_store.cpp
  modules/manager/wait/poll_wait.cpp
  modules/manager/wait/wait_channels.cpp
  modules/signals/process_signals.cpp)
target_include_directories(process_storage_contract PRIVATE "${XV_ROOT}")
target_compile_features(process_storage_contract PRIVATE cxx_std_20)
target_compile_options(process_storage_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(process_storage_contract PRIVATE Threads::Threads)
set_target_properties(process_storage_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(process_storage_contract)
xv_add_driver_interfaces(process_storage_contract)
xv_add_fs_interfaces(process_storage_contract)
xv_add_process_interfaces(process_storage_contract)
xv_add_process_core_modules(process_storage_contract)
xv_add_scheduler_interfaces(process_storage_contract)
target_compile_definitions(process_storage_contract PRIVATE XV_SCHEDULER_CONTRACT_TEST)

add_executable(process_groups_contract
  "${XV_ROOT}/tests/process_groups_contract.cpp"
  "${XV_ROOT}/tests/process_groups_checks.cpp"
  "${XV_ROOT}/tests/signal_checks.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp")
xv_add_process_implementation_partitions(process_groups_contract
  modules/manager/groups/process_groups.cpp
  modules/manager/groups/terminal_control.cpp)
target_include_directories(process_groups_contract PRIVATE "${XV_ROOT}")
target_compile_features(process_groups_contract PRIVATE cxx_std_20)
target_compile_options(process_groups_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(process_groups_contract PRIVATE Threads::Threads)
set_target_properties(process_groups_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(process_groups_contract)
xv_add_driver_interfaces(process_groups_contract)
xv_add_fs_interfaces(process_groups_contract)
xv_add_process_interfaces(process_groups_contract)
xv_add_process_group_internals(process_groups_contract)

add_executable(network_contract
  "${XV_ROOT}/tests/network_contract.cpp"
  "${XV_ROOT}/tests/packet_reassembly.cpp"
  "${XV_ROOT}/tests/firewall_contract.cpp"
  "${XV_ROOT}/tests/tcp_contract.cpp"
  "${XV_ROOT}/tests/tcp_buffers.cpp"
  "${XV_ROOT}/tests/tcp_registry.cpp"
  "${XV_ROOT}/tests/tcp_protocol_flow.cpp"
  "${XV_ROOT}/tests/network_interfaces.cpp"
  "${XV_ROOT}/tests/network_control.cpp"
  "${XV_ROOT}/tests/bridge_contract.cpp"
  "${XV_ROOT}/tests/dhcp_contract.cpp"
  "${XV_ROOT}/tests/network_test_device.cpp"
  "${XV_ROOT}/tests/network_test_platform.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp"
)
include("${XV_ROOT}/cmake/net-modules.cmake")
xv_add_net_modules(network_contract)
target_compile_definitions(network_contract PRIVATE XV_NET_CONTRACT_TEST)
target_include_directories(network_contract PRIVATE "${XV_ROOT}")
target_compile_features(network_contract PRIVATE cxx_std_20)
target_compile_options(network_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(network_contract PRIVATE Threads::Threads)
set_target_properties(network_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
xv_add_sync_modules(network_contract)
xv_add_driver_interfaces(network_contract)
xv_add_route_interfaces(network_contract)

add_executable(dns_contract "${XV_ROOT}/tests/dns_contract.cpp" "${XV_ROOT}/user/runtime/dns/codec.cpp")
target_include_directories(dns_contract PRIVATE "${XV_ROOT}")
target_compile_features(dns_contract PRIVATE cxx_std_20)
target_compile_options(dns_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(dns_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(http_contract "${XV_ROOT}/tests/http_contract.cpp" "${XV_ROOT}/user/runtime/http/codec.cpp")
target_include_directories(http_contract PRIVATE "${XV_ROOT}")
target_compile_features(http_contract PRIVATE cxx_std_20)
target_compile_options(http_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(http_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(password_hash_contract "${XV_ROOT}/tests/password_hash_contract.cpp")
target_include_directories(password_hash_contract PRIVATE "${XV_ROOT}")
target_compile_features(password_hash_contract PRIVATE cxx_std_20)
target_compile_options(password_hash_contract PRIVATE -O2 -Wall -Wextra -Werror)
set_target_properties(password_hash_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(vm_contract
  "${XV_ROOT}/tests/vm_contract.cpp"
  "${XV_ROOT}/tests/virtual_address_pool_contract.cpp"
  "${XV_ROOT}/tests/address_space_contract.cpp"
  "${XV_ROOT}/tests/address_space_threads.cpp"
  "${XV_ROOT}/kernel/services/memory/modules/address_space/address_space_access.cpp"
  "${XV_ROOT}/kernel/services/memory/modules/address_space/address_space.cpp"
  "${XV_ROOT}/tests/allocator_test_platform.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/memory/layout/virtual_address_pool.cpp"
    "${XV_ROOT}/kernel/core/memory/slab/slab_cache.cpp"
  "${XV_ROOT}/kernel/core/memory/slab/slab_service.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/allocator_service.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/buddy/buddy_page_allocator.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/freelist/freelist_page_allocator.cpp"
  "${XV_ROOT}/kernel/core/memory/boot/boot_memory.cpp"
  "${XV_ROOT}/kernel/core/memory/paging/vm.cpp"
  "${XV_ROOT}/kernel/core/memory/paging/sv39_page_table.cpp"
  "${XV_ROOT}/kernel/core/support/string.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp")
target_sources(vm_contract PRIVATE FILE_SET vm_test_modules TYPE CXX_MODULES
  BASE_DIRS "${XV_ROOT}/tests" FILES "${XV_ROOT}/tests/vm_arch.cppm" "${XV_ROOT}/tests/vm_print.cppm"
    "${XV_ROOT}/tests/vm_process.cppm")
xv_add_address_space_interface(vm_contract)
xv_add_bus_interfaces(vm_contract)
xv_add_memory_routes(vm_contract)
xv_add_address_space_flow(vm_contract)
xv_add_memory_modules(vm_contract)
xv_add_sync_modules(vm_contract)
xv_add_runtime_module(vm_contract)
target_include_directories(vm_contract PRIVATE "${XV_ROOT}")
target_compile_features(vm_contract PRIVATE cxx_std_20)
target_compile_options(vm_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions -fno-builtin)
target_compile_definitions(vm_contract PRIVATE LAB_PGTBL SOL_PGTBL)
target_link_libraries(vm_contract PRIVATE Threads::Threads)
set_target_properties(vm_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

# Header-only flow utility; the executable itself needs no C++ standard library.
add_executable(flow_contract "${XV_ROOT}/tests/flow_contract.cpp")
target_include_directories(flow_contract PRIVATE "${XV_ROOT}")
target_compile_features(flow_contract PRIVATE cxx_std_20)
target_compile_options(flow_contract PRIVATE -O2 -Wall -Wextra -Werror
  -nostdinc++ -fno-exceptions -fno-rtti)
set_target_properties(flow_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

# Exercise the original conditional source with explicit test-only lab services.
# STATS=7 is a fixture selector, not a new production device ABI.
add_executable(stats_contract
  "${XV_ROOT}/tests/stats_contract.cpp"
  "${XV_ROOT}/tests/stats_driver.cpp"
  "${XV_ROOT}/tests/stats_process.cpp"
  "${XV_ROOT}/tests/stats_fs.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/support/stats.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp")
target_sources(stats_contract PRIVATE FILE_SET stats_unused_memory TYPE CXX_MODULES
  BASE_DIRS "${XV_ROOT}/tests" FILES "${XV_ROOT}/tests/stats_memory.cppm")
xv_add_sync_modules(stats_contract)
xv_add_driver_interfaces(stats_contract)
xv_add_fs_interfaces(stats_contract)
xv_add_process_interfaces(stats_contract)
xv_add_route_interfaces(stats_contract)
target_include_directories(stats_contract PRIVATE "${XV_ROOT}")
target_compile_features(stats_contract PRIVATE cxx_std_20)
target_compile_definitions(stats_contract PRIVATE LAB_LOCK LAB_PGTBL STATS=7)
target_compile_options(stats_contract PRIVATE -O2 -Wall -Wextra -Werror
  -Wno-unused-parameter -Wno-sign-compare -fno-rtti -fno-exceptions)
target_link_libraries(stats_contract PRIVATE Threads::Threads)
set_target_properties(stats_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(rb_tree_contract "${XV_ROOT}/tests/rb_tree_contract.cpp")
target_include_directories(rb_tree_contract PRIVATE "${XV_ROOT}")
target_compile_features(rb_tree_contract PRIVATE cxx_std_20)
target_compile_options(rb_tree_contract PRIVATE -O2 -Wall -Wextra -Werror)
set_target_properties(rb_tree_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

foreach(contract support_containers scheduling_policy)
  add_executable(${contract}_contract "${XV_ROOT}/tests/${contract}_contract.cpp")
  target_include_directories(${contract}_contract PRIVATE "${XV_ROOT}")
  target_compile_features(${contract}_contract PRIVATE cxx_std_20)
  target_compile_options(${contract}_contract PRIVATE -O2 -Wall -Wextra -Werror)
  set_target_properties(${contract}_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
endforeach()

add_executable(slab_contract
  "${XV_ROOT}/tests/slab_contract.cpp"
  "${XV_ROOT}/tests/allocator_test_platform.cpp"
  "${XV_ROOT}/tests/sync_test_platform.cpp"
  "${XV_ROOT}/kernel/core/memory/layout/virtual_address_pool.cpp"
  "${XV_ROOT}/kernel/core/memory/slab/slab_cache.cpp"
  "${XV_ROOT}/kernel/core/memory/slab/slab_service.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/allocator_service.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/buddy/buddy_page_allocator.cpp"
  "${XV_ROOT}/kernel/core/memory/allocator/freelist/freelist_page_allocator.cpp"
  "${XV_ROOT}/kernel/core/memory/boot/boot_memory.cpp"
  "${XV_ROOT}/kernel/core/memory/paging/sv39_page_table.cpp"
  "${XV_ROOT}/kernel/core/sync/spin/spinlock.cpp"
  "${XV_ROOT}/kernel/core/sync/sleep/sleeplock.cpp")
xv_add_memory_modules(slab_contract)
xv_add_sync_modules(slab_contract)
target_include_directories(slab_contract PRIVATE "${XV_ROOT}")
target_compile_features(slab_contract PRIVATE cxx_std_20)
target_compile_options(slab_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
target_link_libraries(slab_contract PRIVATE Threads::Threads)
set_target_properties(slab_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

target_compile_definitions(slab_contract PRIVATE XV_DEFAULT_SLAB_BITMAP=$<STREQUAL:${XV_SLAB_ALLOCATOR},bitmap>)

add_executable(ext3_jbd_contract "${XV_ROOT}/tests/ext3_jbd_contract.cpp" "${XV_ROOT}/user/fs/backends/ext3/jbd.cpp")
target_include_directories(ext3_jbd_contract PRIVATE "${XV_ROOT}")
target_compile_features(ext3_jbd_contract PRIVATE cxx_std_20)
target_compile_options(ext3_jbd_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(ext3_jbd_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

# Native FS contracts exercise the same C++ modules as guest plugins.
add_library(xv_options INTERFACE)
target_compile_features(xv_options INTERFACE cxx_std_20)
target_include_directories(xv_options INTERFACE "${XV_ROOT}")
target_compile_options(xv_options INTERFACE -O2 -fno-builtin -fno-rtti -fno-exceptions)
add_subdirectory("${XV_ROOT}/user/fs" "user-fs-modules")
add_executable(ext3_volume_contract "${XV_ROOT}/tests/ext3_volume_contract.cpp")
target_link_libraries(ext3_volume_contract PRIVATE user_fs_ext3)
set_property(TARGET ext3_volume_contract PROPERTY CXX_SCAN_FOR_MODULES ON)
target_include_directories(ext3_volume_contract PRIVATE "${XV_ROOT}")
target_compile_features(ext3_volume_contract PRIVATE cxx_std_20)
target_compile_options(ext3_volume_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(ext3_volume_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_library(ext3_image SHARED "${XV_ROOT}/tools/mkfs/ext3_image.cpp"
  "${XV_ROOT}/user/fs/backends/ext3/volume.cpp" "${XV_ROOT}/user/fs/backends/ext3/mutate.cpp" "${XV_ROOT}/user/fs/backends/ext3/jbd.cpp")
target_include_directories(ext3_image PRIVATE "${XV_ROOT}")
target_compile_features(ext3_image PRIVATE cxx_std_20)
target_compile_options(ext3_image PRIVATE -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions)
set_target_properties(ext3_image PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
add_executable(exec_snapshot_contract "${XV_ROOT}/tests/exec_snapshot_contract.cpp")
xv_add_process_exec_interfaces(exec_snapshot_contract)
xv_add_virtual_pool_modules(exec_snapshot_contract)
xv_add_character_service(exec_snapshot_contract)
target_sources(exec_snapshot_contract PRIVATE FILE_SET snapshot_memory_routes TYPE CXX_MODULES
  BASE_DIRS "${XV_ROOT}/kernel"
  FILES "${XV_ROOT}/kernel/routing/boundary/contracts/memory_routes.cppm")
target_include_directories(exec_snapshot_contract PRIVATE "${XV_ROOT}")
target_compile_features(exec_snapshot_contract PRIVATE cxx_std_20)
target_compile_options(exec_snapshot_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(exec_snapshot_contract PRIVATE Threads::Threads)
set_target_properties(exec_snapshot_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
target_link_libraries(mkfs PRIVATE ext3_image)
set_target_properties(mkfs PROPERTIES BUILD_RPATH "$ORIGIN")

add_executable(system_accounting_contract "${XV_ROOT}/tests/system_accounting_contract.cpp")
target_include_directories(system_accounting_contract PRIVATE "${XV_ROOT}")
target_compile_features(system_accounting_contract PRIVATE cxx_std_20)
target_compile_options(system_accounting_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(system_accounting_contract PRIVATE Threads::Threads)
set_target_properties(system_accounting_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(deadline_queue_contract "${XV_ROOT}/tests/deadline_queue_contract.cpp")
target_include_directories(deadline_queue_contract PRIVATE "${XV_ROOT}")
target_compile_features(deadline_queue_contract PRIVATE cxx_std_20)
target_compile_options(deadline_queue_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(deadline_queue_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(user_printf_contract "${XV_ROOT}/tests/user_printf_contract.cpp" "${XV_ROOT}/user/runtime/printf.cpp")
target_include_directories(user_printf_contract PRIVATE "${XV_ROOT}")
target_compile_features(user_printf_contract PRIVATE cxx_std_20)
target_compile_options(user_printf_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-builtin -Wno-format)
set_target_properties(user_printf_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(userfs_memory_contract "${XV_ROOT}/tests/userfs_memory_contract.cpp")
target_link_libraries(userfs_memory_contract PRIVATE user_fs_ramfs)
set_property(TARGET userfs_memory_contract PROPERTY CXX_SCAN_FOR_MODULES ON)
target_include_directories(userfs_memory_contract PRIVATE "${XV_ROOT}")
target_compile_features(userfs_memory_contract PRIVATE cxx_std_20)
target_compile_options(userfs_memory_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(userfs_memory_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(xv6_volume_contract "${XV_ROOT}/tests/xv6_volume_contract.cpp")
target_link_libraries(xv6_volume_contract PRIVATE user_fs_xv6)
set_property(TARGET xv6_volume_contract PROPERTY CXX_SCAN_FOR_MODULES ON)
target_include_directories(xv6_volume_contract PRIVATE "${XV_ROOT}")
target_compile_features(xv6_volume_contract PRIVATE cxx_std_20)
target_compile_options(xv6_volume_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG -fno-builtin)
set_target_properties(xv6_volume_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(boot_assets_contract "${XV_ROOT}/tests/boot_assets_contract.cpp")
target_include_directories(boot_assets_contract PRIVATE "${XV_ROOT}")
target_compile_features(boot_assets_contract PRIVATE cxx_std_20)
target_compile_options(boot_assets_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(boot_assets_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(ext4_volume_contract "${XV_ROOT}/tests/ext4_volume_contract.cpp")
target_link_libraries(ext4_volume_contract PRIVATE user_fs_ext4)
set_property(TARGET ext4_volume_contract PROPERTY CXX_SCAN_FOR_MODULES ON)
target_include_directories(ext4_volume_contract PRIVATE "${XV_ROOT}")
target_compile_features(ext4_volume_contract PRIVATE cxx_std_20)
target_compile_options(ext4_volume_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(ext4_volume_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(device_tree_contract "${XV_ROOT}/tests/device_tree_contract.cpp"
  "${XV_ROOT}/kernel/hardware/modules/discovery/device_tree.cpp")
target_include_directories(device_tree_contract PRIVATE "${XV_ROOT}")
target_compile_features(device_tree_contract PRIVATE cxx_std_20)
target_compile_options(device_tree_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(device_tree_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(driver_matching_contract "${XV_ROOT}/tests/driver_matching_contract.cpp")
target_include_directories(driver_matching_contract PRIVATE "${XV_ROOT}")
target_compile_features(driver_matching_contract PRIVATE cxx_std_20)
target_compile_options(driver_matching_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(driver_matching_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(vim_buffer_contract "${XV_ROOT}/tests/vim_buffer_contract.cpp"
  "${XV_ROOT}/user/apps/terminal/vim/buffer.cpp")
target_include_directories(vim_buffer_contract PRIVATE "${XV_ROOT}")
target_compile_features(vim_buffer_contract PRIVATE cxx_std_20)
target_compile_options(vim_buffer_contract PRIVATE -O2 -Wall -Wextra -Werror -fno-builtin)
set_target_properties(vim_buffer_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")

add_executable(serial_line_contract "${XV_ROOT}/tests/serial_line_contract.cpp")
target_include_directories(serial_line_contract PRIVATE "${XV_ROOT}")
target_compile_features(serial_line_contract PRIVATE cxx_std_20)
target_compile_options(serial_line_contract PRIVATE -O2 -Wall -Wextra -Werror -UNDEBUG)
set_target_properties(serial_line_contract PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${XV_OUTPUT_DIR}")
