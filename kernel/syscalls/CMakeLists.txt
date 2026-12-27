target_sources(kernel PRIVATE FILE_SET syscall_modules TYPE CXX_MODULES
  FILES
    boundary/syscall.cppm
    internal/arguments.cppm
    internal/registry.cppm
    modules/handlers/extensions.cpp
    modules/handlers/sysrouteinfo.cpp
    modules/handlers/syssandbox.cpp
    modules/handlers/sysmqueue.cpp
    modules/handlers/sysipc.cpp
    modules/handlers/syspoll.cpp
    modules/handlers/sysfile.cpp
    modules/handlers/sysproc.cpp
    modules/handlers/sysnetctl.cpp
    modules/handlers/syssocket.cpp
    modules/handlers/sysvm.cpp
)

target_sources(kernel PRIVATE boundary/syscall.cpp internal/arguments.cpp internal/registry.cpp)
