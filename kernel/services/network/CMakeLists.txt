include("${PROJECT_SOURCE_DIR}/cmake/net-modules.cmake")
xv_add_net_modules(kernel)
target_sources(kernel PRIVATE
  boundary/kernel_routes.cpp
  internal/platform/kernel_platform.cpp)
