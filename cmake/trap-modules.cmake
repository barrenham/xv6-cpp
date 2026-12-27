function(xv_add_trap_modules target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/lower/traps")
  target_sources(${target} PRIVATE
    FILE_SET trap_modules TYPE CXX_MODULES
    BASE_DIRS "${module_root}"
    FILES
      "${module_root}/boundary/trap.cppm"
      "${module_root}/modules/event/trap_event.cppm"
      "${module_root}/modules/dispatch/trap_dispatcher.cppm"
      "${module_root}/modules/controller/trap_controller.cppm"
      "${module_root}/modules/controller/flow.cppm"
      "${module_root}/modules/dispatch/flow.cppm"
      "${module_root}/modules/handlers/handlers.cppm"
      "${module_root}/internal/platform/platform.cppm"
  )
  set_property(TARGET ${target} PROPERTY CXX_SCAN_FOR_MODULES ON)
endfunction()
