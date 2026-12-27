include("${PROJECT_SOURCE_DIR}/cmake/timer-modules.cmake")
xv_add_timer_modules(kernel)
target_sources(kernel PRIVATE internal/service.cpp internal/kernel_platform.cpp
  modules/clock/tick_clock.cpp)
