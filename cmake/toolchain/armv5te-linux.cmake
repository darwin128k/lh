# ARM926 Linux tests under QEMU, without NEON or unaligned word accesses.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR armv5te)

set(CMAKE_C_COMPILER arm-linux-gnueabi-gcc)
set(CMAKE_ASM_COMPILER arm-linux-gnueabi-gcc)

set(CMAKE_C_FLAGS_INIT "-march=armv5te -marm")
set(CMAKE_ASM_FLAGS_INIT "-march=armv5te -marm")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")

find_program(LH_ARM32_EMULATOR NAMES qemu-arm-static qemu-arm REQUIRED)
set(CMAKE_CROSSCOMPILING_EMULATOR "${LH_ARM32_EMULATOR};-cpu;arm926")

set(CMAKE_FIND_ROOT_PATH /usr/arm-linux-gnueabi)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
