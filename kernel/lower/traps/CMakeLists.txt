include("${PROJECT_SOURCE_DIR}/cmake/trap-modules.cmake")
xv_add_trap_modules(kernel)
target_sources(kernel PRIVATE
  modules/arch/riscv/kernelvec.S
  modules/arch/riscv/trampoline.S
  modules/arch/riscv/entry.cpp
  modules/arch/riscv/kernel_platform.cpp
  modules/dispatch/trap_dispatcher.cpp
  modules/controller/trap_controller.cpp
  modules/handlers/system_call.cpp
  modules/handlers/external_interrupt.cpp
  modules/handlers/timer_interrupt.cpp
  modules/handlers/page_fault.cpp
  boundary/service.cpp
)

target_sources(kernel PRIVATE boundary/route_bindings.cpp)
