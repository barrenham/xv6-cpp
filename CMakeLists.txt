cmake_minimum_required(VERSION 3.28)
project(xv_labs_cpp_2026 VERSION 0.0.4 LANGUAGES CXX ASM)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(XV_RAM_MB 128 CACHE STRING "QEMU RAM size in MiB (kernel discovers it from DTB)")
if(NOT XV_RAM_MB MATCHES "^[1-9][0-9]*$")
  message(FATAL_ERROR "XV_RAM_MB must be a positive integer")
endif()
set(XV_KERNEL_STACK_MIB 2 CACHE STRING "Reserved virtual kernel stack size per process in MiB")
if(NOT XV_KERNEL_STACK_MIB MATCHES "^(2|4|8|16|32|64)$")
  message(FATAL_ERROR "XV_KERNEL_STACK_MIB must be a power of two between 2 and 64")
endif()
set(XV_CPUS 5 CACHE STRING "Number of QEMU harts")
set(XV_GDB_PORT 26000 CACHE STRING "QEMU GDB port")
set(XV_DISPLAY_WIDTH 1280 CACHE STRING "Framebuffer width (640..1920)")
set(XV_DISPLAY_HEIGHT 800 CACHE STRING "Framebuffer height (480..1080)")
if(NOT XV_DISPLAY_WIDTH MATCHES "^[1-9][0-9]*$" OR
   XV_DISPLAY_WIDTH LESS 640 OR XV_DISPLAY_WIDTH GREATER 1920 OR
   NOT XV_DISPLAY_HEIGHT MATCHES "^[1-9][0-9]*$" OR
   XV_DISPLAY_HEIGHT LESS 480 OR XV_DISPLAY_HEIGHT GREATER 1080)
  message(FATAL_ERROR "Display dimensions must be within 640x480..1920x1080")
endif()
find_program(XV_LLD ld.lld HINTS "$ENV{CONDA_PREFIX}/bin" REQUIRED)
find_program(XV_HOST_CLANG clang++ HINTS "$ENV{CONDA_PREFIX}/bin" REQUIRED)
find_program(XV_QEMU qemu-system-riscv64 HINTS "$ENV{CONDA_PREFIX}/bin" REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_library(xv_options INTERFACE)
target_include_directories(xv_options INTERFACE "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/user/include")
target_compile_definitions(xv_options INTERFACE LAB_PGTBL SOL_PGTBL LAB_NET XV_KERNEL_STACK_MIB=${XV_KERNEL_STACK_MIB})
target_compile_options(xv_options INTERFACE
  -march=rv64gc -mabi=lp64d -mcmodel=medany -mno-relax
  -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie
  -fno-omit-frame-pointer -g -O1
  "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-fno-use-cxa-atexit;-fno-unwind-tables;-fno-asynchronous-unwind-tables;-nostdinc++;-Wall;-Wextra;-Werror;-Wno-write-strings;-Wno-writable-strings;-Wno-unused-parameter;-Wno-sign-compare;-Wno-missing-field-initializers>"
)
# Direct LLD linkage makes host libraries and C++ startup objects impossible to pull in.
set(CMAKE_CXX_LINK_EXECUTABLE "${XV_LLD} <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>")
option(XV_NET_DHCP "Acquire network addresses with DHCP at boot" ON)
add_subdirectory(kernel)
target_compile_definitions(kernel PRIVATE XV_KERNEL_VERSION="${PROJECT_VERSION}" XV_KERNEL_COMPILER="${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
target_compile_definitions(kernel PRIVATE XV_NET_BOOT_DHCP=$<BOOL:${XV_NET_DHCP}>)
add_subdirectory(examples/kernel-driver modules)
set(XV_KMOD_ELF "${PROJECT_BINARY_DIR}/modules/virtio_block.elf")
add_subdirectory(drivers)
add_subdirectory(user)
string(APPEND XV_FS_ENTRIES "file\t0644\t/usr/lib/drivers/vblk.elf\t${XV_KMOD_ELF}\n")
list(APPEND XV_USER_BINARIES "${XV_KMOD_ELF}")
add_subdirectory(tools/mkfs)
configure_file(README.xv6 "${PROJECT_BINARY_DIR}/README" COPYONLY)
set(XV_FILESYSTEM "ext3" CACHE STRING "Filesystem for newly created system images (ext3 or xv6)")
set_property(CACHE XV_FILESYSTEM PROPERTY STRINGS ext3 xv6)
if(NOT XV_FILESYSTEM MATCHES "^(ext3|xv6)$")
  message(FATAL_ERROR "XV_FILESYSTEM must be ext3 or xv6")
endif()
set(XV_FS_DIRECTORIES "")
foreach(directory /bin /sbin /usr /usr/tests /usr/lib /usr/lib/fsplugins /usr/lib/drivers /usr/share /usr/share/doc /usr/share/doc/xv6 /dev /proc /kpaths /etc /etc/fsplugins /home /data)
  string(APPEND XV_FS_DIRECTORIES "dir\t0755\t${directory}\n")
endforeach()
string(APPEND XV_FS_DIRECTORIES "dir\t01777\t/tmp\ndir\t0700\t/root\n")
file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/fs-manifest.tsv"
  CONTENT "${XV_FS_DIRECTORIES}file\t0644\t/usr/share/doc/xv6/README\t${PROJECT_BINARY_DIR}/README\n${XV_FS_ENTRIES}")
set(XV_IMAGE_DEPENDENCIES
  host_mkfs fs-plugin-sample "${PROJECT_BINARY_DIR}/mkfs" "${PROJECT_BINARY_DIR}/fs-manifest.tsv"
  "${PROJECT_BINARY_DIR}/README" ${XV_USER_BINARIES} ${XV_FS_ASSETS})
add_custom_command(OUTPUT "${PROJECT_BINARY_DIR}/fs.img"
  COMMAND "${PROJECT_BINARY_DIR}/mkfs" "${PROJECT_BINARY_DIR}/fs.img" --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv" --filesystem "${XV_FILESYSTEM}"
  DEPENDS ${XV_IMAGE_DEPENDENCIES}
  VERBATIM)
add_custom_target(image ALL DEPENDS "${PROJECT_BINARY_DIR}/fs.img")
# Keep test enrollment independent of the disk used by interactive QEMU sessions.
add_custom_command(OUTPUT "${PROJECT_BINARY_DIR}/fs-test.img"
  COMMAND "${PROJECT_BINARY_DIR}/mkfs" "${PROJECT_BINARY_DIR}/fs-test.img" --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv" --filesystem "${XV_FILESYSTEM}"
  DEPENDS ${XV_IMAGE_DEPENDENCIES}
  VERBATIM)
add_custom_target(test-image ALL DEPENDS "${PROJECT_BINARY_DIR}/fs-test.img")
# Runtime boundary and live-install tests inspect the optional ELF too.
add_dependencies(test-image user_ext4_plugin)
add_test(NAME characters_contract COMMAND "${PROJECT_BINARY_DIR}/fs_contract" --characters)
set_tests_properties(characters_contract PROPERTIES TIMEOUT 10 LABELS characters)
add_test(NAME kernel_route_boundary COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/kernel_route_boundary.py"
  --build "${PROJECT_BINARY_DIR}" --nm "${CMAKE_NM}")
set_tests_properties(kernel_route_boundary PROPERTIES TIMEOUT 10 LABELS routing)
add_test(NAME kernel_source_boundary COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/kernel_source_boundary.py" --build "${PROJECT_BINARY_DIR}")
set_tests_properties(kernel_source_boundary PROPERTIES TIMEOUT 10 LABELS "fs;module")
add_test(NAME device_elf_boundary COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/device_elf_boundary.py"
  --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
  --nm "$ENV{CONDA_PREFIX}/bin/llvm-nm")
set_tests_properties(device_elf_boundary PROPERTIES TIMEOUT 30 LABELS "driver;module")
foreach(kmod_cpus 1 5)
  add_test(NAME kernel_driver_boot_${kmod_cpus}cpu
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/kmod_boot.py"
      --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel>
      --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${kmod_cpus})
  set_tests_properties(kernel_driver_boot_${kmod_cpus}cpu PROPERTIES
    TIMEOUT 180 RUN_SERIAL TRUE LABELS "driver;module;boot")
  add_test(NAME driver_dependencies_${kmod_cpus}cpu
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/driver_dependencies.py"
      --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel>
      --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${PROJECT_BINARY_DIR}/fs-test.img" --compiler "${CMAKE_CXX_COMPILER}" --cpus ${kmod_cpus})
  set_tests_properties(driver_dependencies_${kmod_cpus}cpu PROPERTIES
    TIMEOUT 180 RUN_SERIAL TRUE LABELS "driver;module;boot")
  add_test(NAME kernel_driver_hotplug_${kmod_cpus}cpu
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/kmod_hotplug.py"
      --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel>
      --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${PROJECT_BINARY_DIR}/fs-test.img" --mkfs "${PROJECT_BINARY_DIR}/mkfs"
      --cmake "${CMAKE_COMMAND}" --cpus ${kmod_cpus})
  set_tests_properties(kernel_driver_hotplug_${kmod_cpus}cpu PROPERTIES
    TIMEOUT 240 RUN_SERIAL TRUE LABELS "driver;module;hotplug")
endforeach()
# Keep explicit coverage of the retained xv6 disk layout and recovery protocol.
add_custom_command(OUTPUT "${PROJECT_BINARY_DIR}/fs-legacy-test.img"
  COMMAND "${PROJECT_BINARY_DIR}/mkfs" "${PROJECT_BINARY_DIR}/fs-legacy-test.img" --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv" --filesystem xv6
  DEPENDS ${XV_IMAGE_DEPENDENCIES}
  VERBATIM)
add_custom_target(legacy-test-image ALL DEPENDS "${PROJECT_BINARY_DIR}/fs-legacy-test.img")
set(XV_ROOTFS_IMAGE "${PROJECT_SOURCE_DIR}/data/rootfs.img" CACHE FILEPATH "Persistent root filesystem; initialized once from the build image")
set(XV_ROOTFS_IMPORT_IMAGE "" CACHE FILEPATH "Explicit optional legacy data volume; empty creates a clean rootfs")
set(XV_ROOTFS_IMPORT_OPTIONS "")
if(XV_ROOTFS_IMPORT_IMAGE)
  list(APPEND XV_ROOTFS_IMPORT_OPTIONS --import-data "${XV_ROOTFS_IMPORT_IMAGE}")
endif()
add_custom_target(rootfs-image
  COMMAND "${CMAKE_COMMAND}" -E env "XV_EXT3_LIBRARY=${PROJECT_BINARY_DIR}/libext3_image.so"
    "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/create_rootfs.py"
    --seed "${PROJECT_BINARY_DIR}/fs.img" --output "${XV_ROOTFS_IMAGE}"
    ${XV_ROOTFS_IMPORT_OPTIONS}
  DEPENDS image VERBATIM)
add_custom_target(rootfs-create
  COMMAND "${CMAKE_COMMAND}" -E env "XV_EXT3_LIBRARY=${PROJECT_BINARY_DIR}/libext3_image.so"
    "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/create_rootfs.py"
    --seed "${PROJECT_BINARY_DIR}/fs.img" --output "${XV_ROOTFS_IMAGE}" --fresh
  DEPENDS image VERBATIM)
add_custom_target(rootfs-update
  COMMAND "${CMAKE_COMMAND}" -E env "XV_EXT3_LIBRARY=${PROJECT_BINARY_DIR}/libext3_image.so"
    "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/update_rootfs.py"
    --seed "${PROJECT_BINARY_DIR}/fs.img" --image "${XV_ROOTFS_IMAGE}"
    --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv"
  DEPENDS image VERBATIM)
add_custom_target(rootfs-convert
  COMMAND "${CMAKE_COMMAND}" -E env "XV_EXT3_LIBRARY=${PROJECT_BINARY_DIR}/libext3_image.so"
    "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/convert_rootfs.py"
    --image "${XV_ROOTFS_IMAGE}" --mkfs "${PROJECT_BINARY_DIR}/mkfs" --filesystem "${XV_FILESYSTEM}"
  DEPENDS host_mkfs VERBATIM)
set(XV_QEMU_OPTIONS -machine virt -bios none -kernel $<TARGET_FILE:kernel>
  -initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
  -m ${XV_RAM_MB}M -smp ${XV_CPUS}
  -global virtio-mmio.force-legacy=false -drive file=${XV_ROOTFS_IMAGE},if=none,format=raw,id=x0
  -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0)
# Let the guest TTY interpret Ctrl-C and retain the QEMU Ctrl-A shortcuts.
list(APPEND XV_QEMU_OPTIONS -chardev stdio,id=xvconsole,mux=on,signal=off
  -serial chardev:xvconsole -mon chardev=xvconsole,mode=readline)
list(APPEND XV_QEMU_OPTIONS -object rng-random,id=rng0,filename=/dev/urandom -device virtio-rng-device,rng=rng0,bus=virtio-mmio-bus.2)
set(XV_NET_BACKEND "user,id=net0" CACHE STRING "QEMU network backend; append hostfwd for inbound UDP")
list(APPEND XV_QEMU_OPTIONS -netdev ${XV_NET_BACKEND} -device e1000,netdev=net0,bus=pcie.0,addr=01.0,mac=52:54:00:12:34:56)
set(XV_HOTPLUG_SLOTS "2" CACHE STRING "Reserved PCIe hotplug ports (0..3)")
if(NOT XV_HOTPLUG_SLOTS MATCHES "^[0-3]$")
  message(FATAL_ERROR "XV_HOTPLUG_SLOTS must be 0..3")
endif()
if(XV_HOTPLUG_SLOTS GREATER 0)
  math(EXPR XV_LAST_HOTPLUG "${XV_HOTPLUG_SLOTS} - 1")
  foreach(slot RANGE 0 ${XV_LAST_HOTPLUG})
    math(EXPR address "16 + ${slot}" OUTPUT_FORMAT HEXADECIMAL)
    math(EXPR chassis "1 + ${slot}")
    list(APPEND XV_QEMU_OPTIONS -device pcie-root-port,id=hotplug${slot},bus=pcie.0,addr=${address},chassis=${chassis})
  endforeach()
endif()
set(XV_QMP_SOCKET "${PROJECT_BINARY_DIR}/qemu.qmp" CACHE FILEPATH "Development QEMU local QMP socket")
list(APPEND XV_QEMU_OPTIONS -qmp unix:${XV_QMP_SOCKET},server=on,wait=off)
add_custom_target(qemu COMMAND "${XV_QEMU}" ${XV_QEMU_OPTIONS} -display none
  DEPENDS kernel user_fsboot rootfs-image USES_TERMINAL)
add_custom_target(qemu-graphics COMMAND "${XV_QEMU}" ${XV_QEMU_OPTIONS}
  -device virtio-gpu-device,bus=virtio-mmio-bus.3,xres=${XV_DISPLAY_WIDTH},yres=${XV_DISPLAY_HEIGHT}
  -device virtio-keyboard-device,bus=virtio-mmio-bus.4
  -device virtio-mouse-device,bus=virtio-mmio-bus.5 -display gtk
  DEPENDS kernel user_fsboot rootfs-image USES_TERMINAL)
set(XV_VNC_DISPLAY "1" CACHE STRING "VNC display number (TCP port 5900 + display)")
if(NOT XV_VNC_DISPLAY MATCHES "^(0|[1-9][0-9]*)$" OR XV_VNC_DISPLAY GREATER 59635)
  message(FATAL_ERROR "XV_VNC_DISPLAY must be an integer from 0 to 59635")
endif()
math(EXPR XV_VNC_PORT "5900 + ${XV_VNC_DISPLAY}")
add_custom_target(qemu-vnc
  COMMAND "${CMAKE_COMMAND}" -E echo "VNC: 0.0.0.0:${XV_VNC_PORT}, ${XV_DISPLAY_WIDTH}x${XV_DISPLAY_HEIGHT} (connect to this server's IP from your VNC client)"
  COMMAND "${XV_QEMU}" ${XV_QEMU_OPTIONS}
    -device virtio-gpu-device,bus=virtio-mmio-bus.3,xres=${XV_DISPLAY_WIDTH},yres=${XV_DISPLAY_HEIGHT} -display none
    -device virtio-keyboard-device,bus=virtio-mmio-bus.4
    -device virtio-mouse-device,bus=virtio-mmio-bus.5
    -vnc "0.0.0.0:${XV_VNC_DISPLAY}"
  DEPENDS kernel user_fsboot rootfs-image USES_TERMINAL VERBATIM)
add_custom_target(qemu-gdb COMMAND "${XV_QEMU}" ${XV_QEMU_OPTIONS} -display none
  -S -gdb tcp::${XV_GDB_PORT} DEPENDS kernel user_fsboot rootfs-image USES_TERMINAL)
enable_testing()
find_program(XV_NM llvm-nm HINTS "$ENV{CONDA_PREFIX}/bin" REQUIRED)
find_program(XV_NINJA ninja REQUIRED)
add_test(NAME fs_runtime_boundary COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/fs_runtime_boundary.py" --kernel $<TARGET_FILE:kernel>
  --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot" --nm "${XV_NM}" --ninja "${XV_NINJA}")
set_tests_properties(fs_runtime_boundary PROPERTIES TIMEOUT 30 LABELS fs)
foreach(cpus IN ITEMS 1 5)
  add_test(NAME fork_progress_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fork_progress.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --cpus ${cpus} --repeat 3 --max-test-seconds 5
    --output "${PROJECT_BINARY_DIR}/fork-progress-${cpus}cpu.json")
  set_tests_properties(fork_progress_${cpus}cpu PROPERTIES
    TIMEOUT 240 LABELS "process;performance" RUN_SERIAL TRUE)
endforeach()
# Build the measured artifacts before starting either exclusive QEMU run.
add_custom_target(fork-performance
  COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${PROJECT_BINARY_DIR}"
    --output-on-failure -R "^fork_progress_"
  DEPENDS kernel test-image USES_TERMINAL)
add_test(NAME password_hash_contract COMMAND "${PROJECT_BINARY_DIR}/password_hash_contract")
set_tests_properties(password_hash_contract PROPERTIES TIMEOUT 15 LABELS users)
add_test(NAME image_layout COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/image_layout.py"
  --mkfs "${PROJECT_BINARY_DIR}/mkfs" --image "${PROJECT_BINARY_DIR}/fs-legacy-test.img"
  --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv")
set_tests_properties(image_layout PROPERTIES TIMEOUT 30 LABELS fs)
add_test(NAME signal_contract COMMAND "${PROJECT_BINARY_DIR}/process_groups_contract" --signals)
set_tests_properties(signal_contract PROPERTIES TIMEOUT 45 LABELS process)
add_test(NAME process_groups_contract COMMAND "${PROJECT_BINARY_DIR}/process_groups_contract")
set_tests_properties(process_groups_contract PROPERTIES TIMEOUT 45 LABELS process)
add_test(NAME process_storage_contract COMMAND "${PROJECT_BINARY_DIR}/process_storage_contract")
set_tests_properties(process_storage_contract PROPERTIES TIMEOUT 45 LABELS process)
add_test(NAME runtime_contract COMMAND "${PROJECT_BINARY_DIR}/runtime_contract")
add_test(NAME print_contract COMMAND "${PROJECT_BINARY_DIR}/print_contract")
set_tests_properties(print_contract PROPERTIES TIMEOUT 10 LABELS runtime)
set_tests_properties(runtime_contract PROPERTIES TIMEOUT 10 LABELS runtime)
add_test(NAME trap_contract COMMAND "${PROJECT_BINARY_DIR}/trap_contract")
set_tests_properties(trap_contract PROPERTIES TIMEOUT 45 LABELS trap)
add_test(NAME fs_contract COMMAND "${PROJECT_BINARY_DIR}/fs_contract" )
set_tests_properties(fs_contract PROPERTIES TIMEOUT 45 LABELS fs)
add_test(NAME process_contract COMMAND "${PROJECT_BINARY_DIR}/process_contract")
set_tests_properties(process_contract PROPERTIES TIMEOUT 45 LABELS process)
add_test(NAME driver_contract COMMAND "${PROJECT_BINARY_DIR}/driver_contract")
set_tests_properties(driver_contract PROPERTIES TIMEOUT 180 LABELS drivers)
add_test(NAME sync_contract COMMAND "${PROJECT_BINARY_DIR}/sync_contract")
set_tests_properties(sync_contract PROPERTIES TIMEOUT 45 LABELS sync)
add_test(NAME boot_smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}")
set_tests_properties(boot_smoke PROPERTIES TIMEOUT 120)
add_test(NAME user_regression COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}" --regression)
# This functional suite includes thousands of durable writes through separate
# filesystem processes. Keep every case and its exact free-page assertion;
# bound the complete command independently from the fork performance gates.
set_tests_properties(user_regression PROPERTIES TIMEOUT 1860 RUN_SERIAL TRUE)
foreach(cpus 1 5)
  add_test(NAME fs_memory_pressure_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --cpus ${cpus} --memory-pressure)
  # Three separate commands each retain their 300s deadline and page assertions.
  # Leave room for their combined work under background scheduling.
  set_tests_properties(fs_memory_pressure_${cpus}cpu PROPERTIES TIMEOUT 600 LABELS "fs;memory" RUN_SERIAL TRUE)
  add_test(NAME fs_memory_pressure_xv6_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-legacy-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --cpus ${cpus} --memory-pressure)
  set_tests_properties(fs_memory_pressure_xv6_${cpus}cpu PROPERTIES TIMEOUT 600 LABELS "fs;memory" RUN_SERIAL TRUE)
  add_test(NAME fs_large_unlink_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --cpus ${cpus} --large-unlink)
  set_tests_properties(fs_large_unlink_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS fs)
  foreach(format ext3 xv6)
    set(partial_image "${PROJECT_BINARY_DIR}/fs-test.img")
    if(format STREQUAL "xv6")
      set(partial_image "${PROJECT_BINARY_DIR}/fs-legacy-test.img")
    endif()
    add_test(NAME fs_partial_write_${format}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --image "${partial_image}"
      --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
      --cpus ${cpus} --usertest partial_write)
    set_tests_properties(fs_partial_write_${format}_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS fs)
    add_test(NAME fs_mount_snapshot_${format}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --image "${partial_image}"
      --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
      --cpus ${cpus} --usertest fourteen --command-timeout 120)
    set_tests_properties(fs_mount_snapshot_${format}_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS fs)
  endforeach()
endforeach()
foreach(kind buddy freelist)
  add_test(NAME allocator_contract_${kind} COMMAND "${PROJECT_BINARY_DIR}/allocator_contract" ${kind})
  set_tests_properties(allocator_contract_${kind} PROPERTIES TIMEOUT 45 LABELS memory)
endforeach()

# Same kernel binary, different firmware-described RAM lengths and mapping edges.
foreach(ram 64 257 2048 2049)
  add_test(NAME ram_${ram}MiB COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/smoke.py"
    --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib ${ram} --boot-only)
  set_tests_properties(ram_${ram}MiB PROPERTIES TIMEOUT 120 LABELS ram)
endforeach()
# These cases touch more than 2 GiB during allocator startup. Keep their
# existing boot deadline meaningful when CTest runs the remaining tests in parallel.
set_tests_properties(ram_2048MiB ram_2049MiB PROPERTIES RUN_SERIAL TRUE)

foreach(cpus 1 5)
  foreach(feature named-pty procfs ramfs userfs fsplugins environment permissions workflow session)
    add_test(NAME ${feature}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
      --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
      --${feature} --cpus ${cpus})
    set_tests_properties(${feature}_${cpus}cpu PROPERTIES TIMEOUT 120 LABELS fs)
  endforeach()

  add_test(NAME devfs_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --devfs --cpus ${cpus})
  set_tests_properties(devfs_${cpus}cpu PROPERTIES TIMEOUT 40 LABELS fs)
  add_test(NAME sigchld_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --sigchld --cpus ${cpus})
  set_tests_properties(sigchld_${cpus}cpu PROPERTIES TIMEOUT 30 LABELS process)
  add_test(NAME nonblock_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --nonblock --cpus ${cpus})
  set_tests_properties(nonblock_${cpus}cpu PROPERTIES TIMEOUT 20 LABELS io)
  add_test(NAME poll_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --poll --cpus ${cpus})
  # Includes a complete boot/login before exercising poll semantics.
  set_tests_properties(poll_${cpus}cpu PROPERTIES TIMEOUT 45 LABELS io)
  add_test(NAME pty_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --pty --cpus ${cpus})
  set_tests_properties(pty_${cpus}cpu PROPERTIES TIMEOUT 35 LABELS tty)
  add_test(NAME jobs_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --jobs --cpus ${cpus})
  set_tests_properties(jobs_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS tty)
  add_test(NAME foreground_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --foreground --cpus ${cpus})
  set_tests_properties(foreground_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS tty)
  add_test(NAME signals_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --signals --cpus ${cpus})
  set_tests_properties(signals_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS process)
  add_test(NAME process_groups_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --process-groups --cpus ${cpus})
  set_tests_properties(process_groups_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS process)
  add_test(NAME tty_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --tty --boot-only --cpus ${cpus})
  set_tests_properties(tty_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS tty)
  add_test(NAME process_scaling_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --process-scaling --cpus ${cpus})
  set_tests_properties(process_scaling_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS process)
endforeach()

foreach(cpus 1 5)
  add_test(NAME network_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(network_${cpus}cpu PROPERTIES TIMEOUT 65 LABELS network)
endforeach()

add_test(NAME network_contract COMMAND "${PROJECT_BINARY_DIR}/network_contract")
set_tests_properties(network_contract PROPERTIES TIMEOUT 10 LABELS network)

foreach(cpus 1 5)
  add_test(NAME socket_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/socket_network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(socket_${cpus}cpu PROPERTIES TIMEOUT 65 LABELS network)
endforeach()

foreach(cpus 1 5)
  add_test(NAME multinet_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} --multi)
  set_tests_properties(multinet_${cpus}cpu PROPERTIES TIMEOUT 65 LABELS network)
endforeach()

foreach(cpus 1 5)
  add_test(NAME netctl_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} --management)
  set_tests_properties(netctl_${cpus}cpu PROPERTIES TIMEOUT 65 LABELS network)
endforeach()

foreach(cpus 1 5)
  add_test(NAME bridge_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/bridge_network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(bridge_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS network)
endforeach()

foreach(cpus 1 5)
  add_test(NAME dhcp_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} --dhcp)
  set_tests_properties(dhcp_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS network)
endforeach()

foreach(cpus 1 5)
  add_test(NAME dns_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/dns_network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(dns_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS network)
endforeach()

add_test(NAME dns_contract COMMAND "${PROJECT_BINARY_DIR}/dns_contract")
set_tests_properties(dns_contract PROPERTIES TIMEOUT 10 LABELS network)

foreach(cpus 1 5)
  add_test(NAME http_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/http_network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(http_${cpus}cpu PROPERTIES TIMEOUT 120 LABELS network)
endforeach()

add_test(NAME http_contract COMMAND "${PROJECT_BINARY_DIR}/http_contract")
set_tests_properties(http_contract PROPERTIES TIMEOUT 10 LABELS network)

foreach(cpus 1 5)
  foreach(kind platform-progress persistence)
    set(extra "")
    if(kind STREQUAL "persistence")
      set(extra --persistent)
    endif()
    add_test(NAME ${kind}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/platform_progress.py"
      --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
      --mkfs "${PROJECT_BINARY_DIR}/mkfs" --cpus ${cpus} ${extra})
    set_tests_properties(${kind}_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS fs)
  endforeach()
endforeach()

add_test(NAME rootfs_image_contract COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/rootfs_image.py"
  --image "${PROJECT_BINARY_DIR}/fs-legacy-test.img" --qemu "${XV_QEMU}")
set_tests_properties(rootfs_image_contract PROPERTIES TIMEOUT 20 LABELS fs)

foreach(allocator buddy freelist)
  add_test(NAME vm_${allocator}_contract COMMAND "${PROJECT_BINARY_DIR}/vm_contract" ${allocator})
  set_tests_properties(vm_${allocator}_contract PROPERTIES TIMEOUT 30 LABELS memory)
endforeach()

# Rebuild the provider and caller privately for VM diagnostics.
set_source_files_properties(
  "${PROJECT_SOURCE_DIR}/kernel/traps/modules/arch/riscv/kernel_platform.cpp"
  "${PROJECT_SOURCE_DIR}/kernel/services/memory/internal/assembly.cpp"
  TARGET_DIRECTORY kernel PROPERTIES COMPILE_DEFINITIONS XV_VM_SELF_TEST=0)
add_test(NAME vm_stack_contract COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/vm_kernel.py"
  --ninja "${XV_NINJA}" --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img")
set_tests_properties(vm_stack_contract PROPERTIES TIMEOUT 90 LABELS memory)

add_test(NAME rootfs_update_contract COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/rootfs_update.py"
  --image "${PROJECT_BINARY_DIR}/fs-legacy-test.img" --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv" --qemu "${XV_QEMU}")
set_tests_properties(rootfs_update_contract PROPERTIES RESOURCE_LOCK rootfs_seed TIMEOUT 45 LABELS fs)
add_test(NAME rootfs_config_contract COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/rootfs_config.py"
  --image "${PROJECT_BINARY_DIR}/fs-test.img" --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv")
set_tests_properties(rootfs_config_contract PROPERTIES RESOURCE_LOCK rootfs_seed TIMEOUT 90 LABELS fs)
foreach(cpus 1 5)
  add_test(NAME rootfs_update_${cpus}cpu COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/rootfs_update_guest.py"
    --qemu "${XV_QEMU}" --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv" --cpus ${cpus})
  set_tests_properties(rootfs_update_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS fs)
endforeach()

foreach(cpus 1 5)
  add_test(NAME firewall_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/network.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} --firewall)
  set_tests_properties(firewall_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS network)
endforeach()

add_test(NAME flow_contract COMMAND "${PROJECT_BINARY_DIR}/flow_contract")
add_test(NAME flow_compile_checks COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/flow_compile_checks.py" --cxx "${XV_HOST_CLANG}")
set_tests_properties(flow_contract flow_compile_checks PROPERTIES TIMEOUT 60 LABELS support)

add_test(NAME stats_contract COMMAND "${PROJECT_BINARY_DIR}/stats_contract")
set_tests_properties(stats_contract PROPERTIES TIMEOUT 30 LABELS support)

add_test(NAME rb_tree_contract COMMAND "${PROJECT_BINARY_DIR}/rb_tree_contract")
set_tests_properties(rb_tree_contract PROPERTIES TIMEOUT 60 LABELS "support;memory")

add_test(NAME support_containers_contract COMMAND "${PROJECT_BINARY_DIR}/support_containers_contract")
add_test(NAME scheduling_policy_contract COMMAND "${PROJECT_BINARY_DIR}/scheduling_policy_contract")
set_tests_properties(support_containers_contract scheduling_policy_contract PROPERTIES TIMEOUT 60 LABELS "support;process")

foreach(cpus 1 5)
  add_test(NAME plugin_contract_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/plugin_contract.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(plugin_contract_${cpus}cpu PROPERTIES TIMEOUT 120 LABELS "plugins;syscall")
  add_test(NAME sandbox_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/sandbox.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(sandbox_${cpus}cpu PROPERTIES TIMEOUT 120 LABELS "sandbox;syscall")
endforeach()

add_test(NAME route_status_1cpu COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/route_status.py" --qemu "${XV_QEMU}"
  --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
  --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus 1)
set_tests_properties(route_status_1cpu PROPERTIES TIMEOUT 120 LABELS "routing;syscall")

foreach(cpus 1 5)
  add_test(NAME scheduler_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib "${XV_RAM_MB}"
    --scheduler --scheduler-policy "${XV_SCHEDULER}" --cpus ${cpus})
  set_tests_properties(scheduler_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS process)
  add_test(NAME scheduler_switch_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/scheduler_switch.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} --initial-policy "${XV_SCHEDULER}")
  set_tests_properties(scheduler_switch_${cpus}cpu PROPERTIES TIMEOUT 300 LABELS "process;scheduler" RUN_SERIAL TRUE)
endforeach()

foreach(physical IN ITEMS buddy freelist)
  add_test(NAME slab_${physical}_contract COMMAND "${PROJECT_BINARY_DIR}/slab_contract" ${physical})
  set_tests_properties(slab_${physical}_contract PROPERTIES TIMEOUT 60 LABELS memory)
  add_test(NAME slab_${physical}_performance COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/slab_performance.py" --binary "${PROJECT_BINARY_DIR}/slab_contract"
    --allocator ${physical} --output "${PROJECT_BINARY_DIR}/slab-${physical}-performance.json")
  set_tests_properties(slab_${physical}_performance PROPERTIES TIMEOUT 60 LABELS "memory;performance" RUN_SERIAL TRUE)
endforeach()

add_test(NAME slab_kernel_performance COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/slab_kernel.py" --qemu "${XV_QEMU}"
  --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img")
set_tests_properties(slab_kernel_performance PROPERTIES TIMEOUT 90 LABELS "memory;performance" RUN_SERIAL TRUE)

add_test(NAME ext3_jbd_contract COMMAND "${PROJECT_BINARY_DIR}/ext3_jbd_contract")
set_tests_properties(ext3_jbd_contract PROPERTIES TIMEOUT 30 LABELS "fs;ext3")

add_test(NAME ext3_volume_contract COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/ext3_volume.py" --contract "${PROJECT_BINARY_DIR}/ext3_volume_contract")
# Three block sizes, allocation faults and native/Linux crash recovery checks
# also run in a low-priority background session; keep every cut point and assert.
set_tests_properties(ext3_volume_contract PROPERTIES TIMEOUT 420 LABELS "fs;ext3" RUN_SERIAL TRUE)

add_test(NAME ext3_image_tools_contract COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/ext3_image_tools.py"
  --mkfs "${PROJECT_BINARY_DIR}/mkfs" --legacy-seed "${PROJECT_BINARY_DIR}/fs-legacy-test.img"
  --ext3-seed "${PROJECT_BINARY_DIR}/fs-test.img" --manifest "${PROJECT_BINARY_DIR}/fs-manifest.tsv")
set_tests_properties(ext3_image_tools_contract PROPERTIES RESOURCE_LOCK rootfs_seed TIMEOUT 90 LABELS "fs;ext3")

# Offline tools must load this build's shared engine, including custom presets.
add_test(NAME exec_snapshot_contract COMMAND "${PROJECT_BINARY_DIR}/exec_snapshot_contract")
set_tests_properties(exec_snapshot_contract PROPERTIES TIMEOUT 30 LABELS "process;fs")
add_test(NAME system_accounting_contract COMMAND "${PROJECT_BINARY_DIR}/system_accounting_contract")
set_tests_properties(system_accounting_contract PROPERTIES TIMEOUT 30 LABELS "process;fs")
add_test(NAME devfs_no_entropy_1cpu COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
  --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
  --allocator "${XV_PAGE_ALLOCATOR}" --ram-mib 128 --devfs --without-entropy --cpus 1)
set_tests_properties(devfs_no_entropy_1cpu PROPERTIES TIMEOUT 120 LABELS "fs;drivers")
get_property(XV_CONFIGURED_TESTS DIRECTORY PROPERTY TESTS)
set_property(TEST ${XV_CONFIGURED_TESTS} APPEND PROPERTY ENVIRONMENT_MODIFICATION
  "XV_EXT3_LIBRARY=set:${PROJECT_BINARY_DIR}/libext3_image.so")

foreach(cpus IN ITEMS 1 5)
  add_test(NAME gpu_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/gpu.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} --width ${XV_DISPLAY_WIDTH} --height ${XV_DISPLAY_HEIGHT})
  set_tests_properties(gpu_${cpus}cpu PROPERTIES TIMEOUT 120 LABELS "drivers;graphics")
endforeach()
foreach(cpus IN ITEMS 1 5)
  add_test(NAME gpu_mapped_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/gpu.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --cpus ${cpus} --width ${XV_DISPLAY_WIDTH} --height ${XV_DISPLAY_HEIGHT} --mapped --vnc)
  set_tests_properties(gpu_mapped_${cpus}cpu PROPERTIES TIMEOUT 120 LABELS "drivers;graphics;memory")
endforeach()
add_test(NAME gpu_absent_1cpu COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/gpu.py" --qemu "${XV_QEMU}"
  --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus 1 --width ${XV_DISPLAY_WIDTH} --height ${XV_DISPLAY_HEIGHT} --without-gpu)
set_tests_properties(gpu_absent_1cpu PROPERTIES TIMEOUT 90 LABELS "drivers;graphics")
add_test(NAME gpu_vnc_5cpu COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/gpu.py" --qemu "${XV_QEMU}"
  --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus 5 --width ${XV_DISPLAY_WIDTH} --height ${XV_DISPLAY_HEIGHT} --vnc)
set_tests_properties(gpu_vnc_5cpu PROPERTIES TIMEOUT 120 LABELS "drivers;graphics")

add_test(NAME fbterm_contract COMMAND "${PROJECT_BINARY_DIR}/fbterm_contract")
set_tests_properties(fbterm_contract PROPERTIES TIMEOUT 30 LABELS "tty;graphics")
foreach(cpus IN ITEMS 1 5)
  add_test(NAME fbterm_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fbterm.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} --width ${XV_DISPLAY_WIDTH} --height ${XV_DISPLAY_HEIGHT})
  set_tests_properties(fbterm_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS "tty;graphics")
endforeach()
add_test(NAME fbterm_absent_1cpu COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/fbterm.py" --qemu "${XV_QEMU}"
  --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus 1 --width ${XV_DISPLAY_WIDTH} --height ${XV_DISPLAY_HEIGHT} --without-gpu)
set_tests_properties(fbterm_absent_1cpu PROPERTIES TIMEOUT 90 LABELS "tty;graphics")

foreach(cpus IN ITEMS 1 5)
  add_test(NAME keyboard_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fbterm.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --cpus ${cpus} --width ${XV_DISPLAY_WIDTH} --height ${XV_DISPLAY_HEIGHT} --keyboard)
  set_tests_properties(keyboard_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS "tty;graphics;input")
endforeach()

add_test(NAME deadline_queue_contract COMMAND "${PROJECT_BINARY_DIR}/deadline_queue_contract")
set_tests_properties(deadline_queue_contract PROPERTIES TIMEOUT 15 LABELS process)

foreach(cpus IN ITEMS 1 5)
  add_test(NAME timers_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tools/profile_timers.py" --qemu "${XV_QEMU}"
    --after $<TARGET_FILE:kernel> --image "${PROJECT_BINARY_DIR}/fs-test.img"
    --cpus ${cpus} --rounds 1
    --output "${PROJECT_BINARY_DIR}/timers-${cpus}cpu/measurements.json")
  set_tests_properties(timers_${cpus}cpu PROPERTIES TIMEOUT 90 LABELS "process;timer" RUN_SERIAL TRUE)
endforeach()

foreach(cpus IN ITEMS 1 5)
  add_test(NAME serial_ux_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/serial_ux.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(serial_ux_${cpus}cpu PROPERTIES TIMEOUT 240 LABELS "tty;serial" RUN_SERIAL TRUE)
endforeach()

add_test(NAME serial_line_contract COMMAND "${PROJECT_BINARY_DIR}/serial_line_contract")
set_tests_properties(serial_line_contract PROPERTIES TIMEOUT 15 LABELS "tty;serial")

add_test(NAME vim_buffer_contract COMMAND "${PROJECT_BINARY_DIR}/vim_buffer_contract")
set_tests_properties(vim_buffer_contract PROPERTIES TIMEOUT 10 LABELS "tty;editor")
foreach(cpus IN ITEMS 1 5)
  add_test(NAME vim_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/vim.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(vim_${cpus}cpu PROPERTIES TIMEOUT 240 LABELS "tty;editor;fs" RUN_SERIAL TRUE)
endforeach()

foreach(cpus IN ITEMS 1 5)
  set(hotplug_network_option)
  if(cpus EQUAL 5)
    set(hotplug_network_option --boot-network)
  endif()
  add_test(NAME device_hotplug_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/device_hotplug.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus} ${hotplug_network_option})
  set_tests_properties(device_hotplug_${cpus}cpu PROPERTIES TIMEOUT 420 LABELS "drivers;hotplug;network" RUN_SERIAL TRUE)
endforeach()

foreach(cpus IN ITEMS 1 5)
  add_test(NAME poweroff_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/poweroff.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(poweroff_${cpus}cpu PROPERTIES TIMEOUT 120 LABELS "boot;power" RUN_SERIAL TRUE)
  add_test(NAME reboot_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/reboot.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(reboot_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS "boot;power" RUN_SERIAL TRUE)
endforeach()

add_test(NAME user_printf_contract COMMAND "${PROJECT_BINARY_DIR}/user_printf_contract")
set_tests_properties(user_printf_contract PROPERTIES TIMEOUT 10 LABELS runtime)

foreach(cpus IN ITEMS 1 5)
  add_test(NAME serial_colors_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/serial_colors.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(serial_colors_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS "tty;shell" RUN_SERIAL TRUE)
endforeach()

# FS boot services must run before any disk filesystem is mounted. These cases
# intentionally supply an unformatted private disk and do not enroll accounts.
foreach(cpus 1 5)
  add_test(NAME fs_bootstrap_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_bootstrap.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --program $<TARGET_FILE:user_fsboottest>
    --cpus ${cpus})
  set_tests_properties(fs_bootstrap_${cpus}cpu PROPERTIES TIMEOUT 100 LABELS "fs;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_service_root_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_service_root.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --program $<TARGET_FILE:user_fsrootboottest>
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(fs_service_root_${cpus}cpu PROPERTIES TIMEOUT 200 LABELS "fs;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_service_boot_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
    --ram-mib "${XV_RAM_MB}" --cpus ${cpus})
  set_tests_properties(fs_service_boot_${cpus}cpu PROPERTIES TIMEOUT 150 LABELS "fs;boot")
endforeach()

add_test(NAME userfs_memory_contract COMMAND "${PROJECT_BINARY_DIR}/userfs_memory_contract")
set_tests_properties(userfs_memory_contract PROPERTIES TIMEOUT 30 LABELS fs)

foreach(cpus 1 5)
  add_test(NAME fs_service_ramfs_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
    --ram-mib "${XV_RAM_MB}" --cpus ${cpus} --ramfs)
  set_tests_properties(fs_service_ramfs_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS "fs;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_service_ramfs_lifecycle_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
    --ram-mib "${XV_RAM_MB}" --cpus ${cpus} --ramfs-service)
  set_tests_properties(fs_service_ramfs_lifecycle_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS "fs;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_service_permissions_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
    --ram-mib "${XV_RAM_MB}" --cpus ${cpus} --permissions)
  set_tests_properties(fs_service_permissions_${cpus}cpu PROPERTIES TIMEOUT 180 LABELS "fs;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_service_procfs_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
    --ram-mib "${XV_RAM_MB}" --cpus ${cpus} --procfs)
  set_tests_properties(fs_service_procfs_${cpus}cpu PROPERTIES TIMEOUT 200 LABELS "fs;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_resources_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_bootstrap.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --program $<TARGET_FILE:user_fsresourcesboottest>
    --cpus ${cpus} --expected
    "fsresourcesboottest: PASS: typed capabilities, isolation and delegated permissions")
  set_tests_properties(fs_resources_${cpus}cpu PROPERTIES TIMEOUT 100 LABELS "fs;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_service_snapshots_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
    --ram-mib "${XV_RAM_MB}" --cpus ${cpus} --snapshots)
  set_tests_properties(fs_service_snapshots_${cpus}cpu PROPERTIES TIMEOUT 150 LABELS "fs;boot")
endforeach()

add_test(NAME xv6_volume_contract COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/xv6_volume.py" --mkfs "${PROJECT_BINARY_DIR}/mkfs"
  --contract "${PROJECT_BINARY_DIR}/xv6_volume_contract")
set_tests_properties(xv6_volume_contract PROPERTIES TIMEOUT 60 LABELS fs)

foreach(cpus 1 5)
  add_test(NAME fs_mount_manager_rpc_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_bootstrap.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --program $<TARGET_FILE:user_fsmgrboottest>
    --cpus ${cpus} --expected "fsmgrboottest: PASS: generic mount RPC, validation, recursion and disconnect")
  set_tests_properties(fs_mount_manager_rpc_${cpus}cpu PROPERTIES TIMEOUT 100 LABELS "fs;boot")
  add_test(NAME fs_partition_volumes_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_partition_volumes.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --program $<TARGET_FILE:user_fsdiskboot>
    --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --mkfs "${PROJECT_BINARY_DIR}/mkfs" --cpus ${cpus})
  set_tests_properties(fs_partition_volumes_${cpus}cpu PROPERTIES TIMEOUT 160 LABELS "fs;boot;volume")
  add_test(NAME fs_storage_capability_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_bootstrap.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --program $<TARGET_FILE:user_fsdiskboot>
    --cpus ${cpus} --data-disk
    --expected "fsdiskboot: PASS: optional disk IO, exclusivity, inheritance and cleanup")
  set_tests_properties(fs_storage_capability_${cpus}cpu PROPERTIES TIMEOUT 100 LABELS "fs;boot")
  foreach(feature userfs fsplugins)
    add_test(NAME fs_service_${feature}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${PROJECT_BINARY_DIR}/fs-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
      --ram-mib "${XV_RAM_MB}" --cpus ${cpus} --${feature})
    set_tests_properties(fs_service_${feature}_${cpus}cpu PROPERTIES TIMEOUT 160 LABELS "fs;boot")
  endforeach()
  foreach(data_format none ext3 xv6)
    set(manager_root "${PROJECT_BINARY_DIR}/fs-test.img")
    if(data_format STREQUAL "ext3")
      set(manager_root "${PROJECT_BINARY_DIR}/fs-legacy-test.img")
    endif()
    add_test(NAME fs_mount_services_${data_format}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/fs_mount_services.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${manager_root}" --mkfs "${PROJECT_BINARY_DIR}/mkfs"
      --data-format ${data_format} --cpus ${cpus})
    set_tests_properties(fs_mount_services_${data_format}_${cpus}cpu PROPERTIES TIMEOUT 260 LABELS "fs;boot")
  endforeach()
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_service_xv6_boot_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-legacy-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
    --ram-mib "${XV_RAM_MB}" --cpus ${cpus})
  set_tests_properties(fs_service_xv6_boot_${cpus}cpu PROPERTIES TIMEOUT 150 LABELS "fs;boot")
  add_test(NAME fs_service_xv6_persistence_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_service_xv6.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-legacy-test.img" --cpus ${cpus})
  set_tests_properties(fs_service_xv6_persistence_${cpus}cpu PROPERTIES TIMEOUT 150 LABELS "fs;boot")
  foreach(contract procfs permissions ramfs)
    add_test(NAME fs_service_xv6_${contract}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/smoke.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --initrd "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${PROJECT_BINARY_DIR}/fs-legacy-test.img" --allocator "${XV_PAGE_ALLOCATOR}"
      --ram-mib "${XV_RAM_MB}" --cpus ${cpus} --${contract})
    set_tests_properties(fs_service_xv6_${contract}_${cpus}cpu PROPERTIES TIMEOUT 150 LABELS "fs;boot")
  endforeach()
endforeach()

# External plugins build in a private project using only the published SDK.
foreach(cpus 1 5)
  foreach(format ext3 xv6)
    if(format STREQUAL "ext3")
      set(plugin_test_image "${PROJECT_BINARY_DIR}/fs-test.img")
    else()
      set(plugin_test_image "${PROJECT_BINARY_DIR}/fs-legacy-test.img")
    endif()
    add_test(NAME fs_elf_plugin_${format}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/fs_elf_plugins.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${plugin_test_image}" --mkfs "${PROJECT_BINARY_DIR}/mkfs"
      --sdk "${PROJECT_SOURCE_DIR}/user/fs/sdk" --example "${PROJECT_SOURCE_DIR}/examples/fs-plugin"
      --cmake "${CMAKE_COMMAND}" --cpus ${cpus})
    set_tests_properties(fs_elf_plugin_${format}_${cpus}cpu PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE
      LABELS "fs;plugin" ENVIRONMENT_MODIFICATION "XV_EXT3_LIBRARY=set:${PROJECT_BINARY_DIR}/libext3_image.so")
  endforeach()
  add_test(NAME fs_elf_root_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_elf_root.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --sdk "${PROJECT_SOURCE_DIR}/user/fs/sdk" --example "${PROJECT_SOURCE_DIR}/examples/fs-plugin"
    --cmake "${CMAKE_COMMAND}" --cpus ${cpus})
  set_tests_properties(fs_elf_root_${cpus}cpu PROPERTIES TIMEOUT 100 RUN_SERIAL TRUE LABELS "fs;plugin;boot")
endforeach()

add_test(NAME boot_assets_contract COMMAND "${PROJECT_BINARY_DIR}/boot_assets_contract")
set_tests_properties(boot_assets_contract PROPERTIES TIMEOUT 10 LABELS "fs;boot")

add_test(NAME ext4_volume_contract COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/ext4_volume.py" --contract "${PROJECT_BINARY_DIR}/ext4_volume_contract")
set_tests_properties(ext4_volume_contract PROPERTIES TIMEOUT 180 LABELS "fs;ext4" RUN_SERIAL TRUE)

foreach(cpus 1 5)
  foreach(block 1024 4096)
    add_test(NAME fs_ext4_${block}_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/fs_ext4.py" --qemu "${XV_QEMU}"
      --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
      --image "${PROJECT_BINARY_DIR}/fs-test.img" --executable "${PROJECT_BINARY_DIR}/user/image/_cppdemo"
      --cpus ${cpus} --block ${block})
    set_tests_properties(fs_ext4_${block}_${cpus}cpu PROPERTIES TIMEOUT 180 RUN_SERIAL TRUE LABELS "fs;ext4")
  endforeach()
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_hotplug_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_hotplug.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --executable "${PROJECT_BINARY_DIR}/user/image/_cppdemo"
    --cmake "${CMAKE_COMMAND}" --cpus ${cpus})
  set_tests_properties(fs_hotplug_${cpus}cpu PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE LABELS "fs;plugin;hotplug")
endforeach()

foreach(cpus 1 5)
  add_test(NAME posix_ipc_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/posix_ipc.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(posix_ipc_${cpus}cpu PROPERTIES TIMEOUT 240 LABELS "io;fs")
endforeach()

add_test(NAME posix_headers_contract COMMAND "${XV_HOST_CLANG}"
  -x c --target=riscv64-unknown-elf -std=c11 -ffreestanding -Wall -Wextra -Werror
  -fsyntax-only "-I${PROJECT_SOURCE_DIR}/user/include" "-I${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/tests/posix_headers.c")
set_tests_properties(posix_headers_contract PROPERTIES TIMEOUT 15 LABELS io)

add_test(NAME device_tree_contract COMMAND "${Python3_EXECUTABLE}"
  "${PROJECT_SOURCE_DIR}/tests/device_tree_contract.py" --qemu "${XV_QEMU}"
  --contract "${PROJECT_BINARY_DIR}/device_tree_contract")
set_tests_properties(device_tree_contract PROPERTIES TIMEOUT 40 LABELS "driver;boot")
add_test(NAME driver_matching_contract COMMAND "${PROJECT_BINARY_DIR}/driver_matching_contract")
set_tests_properties(driver_matching_contract PROPERTIES TIMEOUT 10 LABELS "driver;module")

foreach(cpus 1 5)
  add_test(NAME device_discovery_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/device_discovery.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --module "${PROJECT_BINARY_DIR}/modules/virtio_block.elf"
    --cpus ${cpus})
  set_tests_properties(device_discovery_${cpus}cpu PROPERTIES TIMEOUT 180 RUN_SERIAL TRUE LABELS "driver;boot")
endforeach()

foreach(cpus 1 5)
  add_test(NAME unix_socket_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/unix_sockets.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --mkfs "${PROJECT_BINARY_DIR}/mkfs"
    --cpus ${cpus})
  set_tests_properties(unix_socket_${cpus}cpu PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE LABELS "io;fs")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_concurrency_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_concurrency.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(fs_concurrency_${cpus}cpu PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE LABELS "fs;io")
endforeach()

foreach(cpus 1 5)
  add_test(NAME memory_mapping_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/memory_mapping.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --mkfs "${PROJECT_BINARY_DIR}/mkfs" --cpus ${cpus})
  set_tests_properties(memory_mapping_${cpus}cpu PROPERTIES TIMEOUT 540 RUN_SERIAL TRUE LABELS memory)
endforeach()

foreach(cpus 1 5)
  add_test(NAME system_extensions_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/system_extensions.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --mkfs "${PROJECT_BINARY_DIR}/mkfs" --cpus ${cpus})
  set_tests_properties(system_extensions_${cpus}cpu PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE LABELS "fs;memory;services")
endforeach()

foreach(cpus 1 5)
  add_test(NAME fs_persistent_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/fs_persistent.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(fs_persistent_${cpus}cpu PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE LABELS "fs;ipc")
endforeach()

foreach(cpus 1 5)
  add_test(NAME thread_core_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/thread_core.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(thread_core_${cpus}cpu PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE LABELS "process;threads")
endforeach()

foreach(cpus 1 5)
  add_test(NAME pthread_runtime_${cpus}cpu COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/pthread_runtime.py" --qemu "${XV_QEMU}"
    --kernel $<TARGET_FILE:kernel> --bootstrap "${PROJECT_BINARY_DIR}/user/image/_fsboot"
    --image "${PROJECT_BINARY_DIR}/fs-test.img" --cpus ${cpus})
  set_tests_properties(pthread_runtime_${cpus}cpu PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE LABELS "process;threads")
endforeach()
