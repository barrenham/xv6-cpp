include("${PROJECT_SOURCE_DIR}/cmake/driver-modules.cmake")
xv_add_driver_modules(kernel)

target_sources(kernel PRIVATE
  FILE_SET pty_internal TYPE CXX_MODULES BASE_DIRS "${PROJECT_SOURCE_DIR}"
  FILES modules/tty/pty/pty.cppm
  internal/plugin_runtime/runtime_internal.cppm internal/plugin_runtime/serial_proxy.cppm
)

target_sources(kernel PRIVATE
  modules/tty/pty/pty.cpp
  modules/tty/core/tty.cpp
  modules/tty/ldisc/n_tty.cpp
  internal/platform/kernel_platform.cpp
  modules/board/qemu_virt.cpp
  internal/plugin_runtime/runtime.cpp
  internal/plugin_runtime/resources.cpp
  internal/plugin_runtime/services.cpp
)

target_sources(kernel PRIVATE boundary/route_bindings.cpp)

include("${PROJECT_SOURCE_DIR}/cmake/charset-tables.cmake")
xv_add_charset_codecs(kernel)
target_sources(kernel PRIVATE modules/charset/registry.cpp)
