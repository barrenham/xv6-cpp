include("${PROJECT_SOURCE_DIR}/cmake/interrupt-modules.cmake")
xv_add_interrupt_modules(kernel)
target_sources(kernel PRIVATE modules/manager.cpp)
