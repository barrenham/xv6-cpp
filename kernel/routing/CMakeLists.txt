include("${PROJECT_SOURCE_DIR}/cmake/routing-modules.cmake")
xv_add_route_interfaces(kernel)
xv_add_memory_routes(kernel)

target_sources(kernel PRIVATE
  modules/bridge/assembly.cpp
  modules/bridge/layer_bridge.cpp
  modules/events/events.cpp)
target_sources(kernel PRIVATE FILE_SET kernel_route_contracts TYPE CXX_MODULES
  FILES
    boundary/contracts/plugin_routes.cppm
    boundary/contracts/services.cppm
    boundary/upper/status.cppm
    modules/events/events.cppm)
