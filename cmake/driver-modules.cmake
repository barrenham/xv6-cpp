function(xv_add_driver_interfaces target)
  target_sources(${target} PRIVATE FILE_SET io_interfaces TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/io"
    FILES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/io/object.cppm")
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/lower/drivers")
  target_sources(${target} PRIVATE
    FILE_SET driver_interfaces TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.."
    FILES
      "${module_root}/boundary/drivers.cppm"
      "${module_root}/boundary/device.cppm"
      "${module_root}/modules/net/ethernet.cppm"
      "${module_root}/modules/serial/serial_port.cppm"
      "${module_root}/modules/tty/core/terminal_output.cppm"
      "${module_root}/modules/console/character_device.cppm"
      "${module_root}/modules/tty/ldisc/line_discipline.cppm"
      "${module_root}/modules/block/block_device.cppm"
      "${module_root}/modules/interrupt/interrupt_controller.cppm"
      "${module_root}/modules/interrupt/interrupt_router.cppm"
  )
  set_property(TARGET ${target} PROPERTY CXX_SCAN_FOR_MODULES ON)
endfunction()

function(xv_add_driver_modules target)
  xv_add_driver_interfaces(${target})
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/lower/drivers")
  target_sources(${target} PRIVATE
    FILE_SET driver_internals TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.."
    FILES
      "${module_root}/modules/tty/ldisc/n_tty.cppm"
      "${module_root}/modules/tty/core/tty.cppm"
      "${module_root}/modules/tty/core/controlling.cppm"
      "${module_root}/modules/interrupt/plic.cppm"
      "${module_root}/internal/platform/platform.cppm"
      "${module_root}/internal/mmio.cppm"
      "${module_root}/modules/rtc/goldfish.cppm"
  )
  if(NOT target STREQUAL "kernel")
    target_sources(${target} PRIVATE FILE_SET driver_internals TYPE CXX_MODULES
      BASE_DIRS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.."
      FILES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../drivers/sdk/virtio.cppm"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../drivers/backends/serial/device.cppm"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../drivers/backends/serial/flow.cppm"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../drivers/backends/entropy/device.cppm"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../drivers/backends/gpu/device.cppm"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../drivers/backends/input/device.cppm")
  endif()
  set_property(TARGET ${target} PROPERTY CXX_SCAN_FOR_MODULES ON)
endfunction()
