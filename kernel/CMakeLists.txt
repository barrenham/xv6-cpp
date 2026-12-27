add_executable(kernel)
target_link_libraries(kernel PRIVATE xv_options)
target_link_options(kernel PRIVATE -z max-page-size=4096 -T "${PROJECT_SOURCE_DIR}/linker/kernel.ld")
set_target_properties(kernel PROPERTIES
  OUTPUT_NAME kernel.elf
  RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}"
  LINK_DEPENDS "${PROJECT_SOURCE_DIR}/linker/kernel.ld"
)

add_subdirectory(core)
add_subdirectory(routing)
add_subdirectory(plugins)
add_subdirectory(services)
add_subdirectory(hardware)
add_subdirectory(drivers)
add_subdirectory(traps)
add_subdirectory(syscalls)
add_subdirectory(interrupts)
add_subdirectory(boot)
