function(xv_add_message_router target)
  get_property(added TARGET ${target} PROPERTY XV_MESSAGE_ROUTER_MODULE)
  if(added)
    return()
  endif()
  set_property(TARGET ${target} PROPERTY XV_MESSAGE_ROUTER_MODULE ON)
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/routing")
  target_sources(${target} PRIVATE FILE_SET message_router TYPE CXX_MODULES
    BASE_DIRS "${root}" FILES "${root}/internal/message_router.cppm")
endfunction()

function(xv_add_bus_interfaces target)
  get_property(added TARGET ${target} PROPERTY XV_BUS_INTERFACES)
  if(added)
    return()
  endif()
  set_property(TARGET ${target} PROPERTY XV_BUS_INTERFACES ON)
  xv_add_message_router(${target})
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/routing")
  target_sources(${target} PRIVATE FILE_SET route_interfaces TYPE CXX_MODULES
    BASE_DIRS "${root}"
    FILES
      "${root}/boundary/routes.cppm")
endfunction()

function(xv_add_route_interfaces target)
  xv_add_bus_interfaces(${target})
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/routing")
  target_sources(${target} PRIVATE FILE_SET service_routes TYPE CXX_MODULES
    BASE_DIRS "${root}" FILES
      "${root}/boundary/contracts/device_routes.cppm"
      "${root}/boundary/contracts/socket_routes.cppm"
      "${root}/boundary/contracts/object_routes.cppm")
endfunction()

function(xv_add_memory_routes target)
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel")
  target_sources(${target} PRIVATE FILE_SET memory_routes TYPE CXX_MODULES
    BASE_DIRS "${root}"
    FILES "${root}/services/memory/boundary/service.cppm"
          "${root}/routing/boundary/contracts/memory_routes.cppm")
endfunction()
