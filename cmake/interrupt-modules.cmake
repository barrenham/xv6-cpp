function(xv_add_interrupt_modules target)
  set(root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/interrupts")
  target_sources(${target} PRIVATE
    "${root}/modules/interrupt_router.cpp"
    "${root}/modules/plic.cpp")
  target_sources(${target} PRIVATE FILE_SET interrupt_modules TYPE CXX_MODULES
    BASE_DIRS "${root}" FILES
      "${root}/boundary/interrupts.cppm"
      "${root}/modules/controller.cppm"
      "${root}/modules/interrupt_router.cppm"
      "${root}/modules/plic.cppm")
endfunction()
