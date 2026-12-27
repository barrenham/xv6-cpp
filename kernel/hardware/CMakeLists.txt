target_sources(kernel PRIVATE modules/discovery/device_tree.cpp)

# Firmware discovery executes before expandable process stacks exist.
set_source_files_properties(modules/discovery/device_tree.cpp PROPERTIES
  COMPILE_OPTIONS "-Wframe-larger-than=2048")
