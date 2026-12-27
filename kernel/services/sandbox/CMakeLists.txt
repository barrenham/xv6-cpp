target_sources(kernel PRIVATE FILE_SET sandbox_modules TYPE CXX_MODULES
  FILES boundary/sandbox.cppm modules/management/internal/api.cppm)
target_sources(kernel PRIVATE boundary/route_bindings.cpp modules/management/manager.cpp)
