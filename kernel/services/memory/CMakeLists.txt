xv_add_address_space_interface(kernel)
xv_add_address_space_flow(kernel)
target_sources(kernel PRIVATE FILE_SET memory_service_internals TYPE CXX_MODULES
  FILES internal/routes.cppm)


target_sources(kernel PRIVATE
  modules/address_space/address_space.cpp
  modules/address_space/address_space_access.cpp
  modules/objects/objects.cpp
  boundary/service.cpp
  internal/route_bindings.cpp)
