function(xv_add_timer_modules target)
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/timer")
  target_sources(${target} PRIVATE FILE_SET timer_modules TYPE CXX_MODULES
    BASE_DIRS "${root}"
    FILES "${root}/boundary/timer.cppm" "${root}/modules/clock/internal/api.cppm" "${root}/modules/clock/flow.cppm"
          "${root}/modules/platform/internal/api.cppm")
endfunction()
