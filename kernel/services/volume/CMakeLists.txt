target_sources(kernel PRIVATE
  FILE_SET volume_interfaces TYPE CXX_MODULES FILES boundary/volume.cppm internal/routes.cppm
)
target_sources(kernel PRIVATE modules/registry/volume.cpp modules/partitions/partitions.cpp)
