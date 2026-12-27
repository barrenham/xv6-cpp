target_sources(kernel PRIVATE
  FILE_SET ipc_modules TYPE CXX_MODULES FILES boundary/ipc.cppm
)
target_sources(kernel PRIVATE boundary/service.cpp modules/local/local.cpp modules/local/named.cpp modules/shared_memory/shared.cpp modules/queue/mqueue.cpp)

target_sources(kernel PRIVATE boundary/route_bindings.cpp)
