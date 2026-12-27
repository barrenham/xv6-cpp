target_sources(kernel PRIVATE FILE_SET plugin_modules TYPE CXX_MODULES FILES boundary/plugins.cppm internal/assembly.cppm)
target_sources(kernel PRIVATE internal/assembly.cpp modules/registry/plugins.cpp)
