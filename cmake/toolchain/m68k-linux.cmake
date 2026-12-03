# Cross-compile LH for the Motorola 68000 family and run its tests under QEMU
# (the user-mode emulator), to check the core on a big-endian 32-bit CPU — the
# Sega Mega Drive's processor — before it meets the console
# (docs/design/drawing.md, section 9).
#
# On Debian / Ubuntu:
#   sudo apt install gcc-m68k-linux-gnu g++-m68k-linux-gnu qemu-user-static
#
#   cmake -S . -B build-m68k -G Ninja \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/m68k-linux.cmake \
#         -DLH_LIBRARY_OPTION_OS=OFF
#   cmake --build build-m68k
#   ctest --test-dir build-m68k
#
# The compiler is Linux's (m68k-linux-gnu): the tests need a C++ runtime and a
# C library, which a bare console has not. The executables are linked
# statically and ctest runs each one through qemu-m68k-static, so nothing of
# the target is installed on the host. The library code is the same that a
# console build compiles; the 68000-only (no 68020 instructions) cartridge
# build is a separate toolchain (m68k-elf).

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR m68k)

set(CMAKE_C_COMPILER m68k-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER m68k-linux-gnu-g++)

set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")

find_program(LH_M68K_EMULATOR NAMES qemu-m68k-static qemu-m68k REQUIRED)
set(CMAKE_CROSSCOMPILING_EMULATOR "${LH_M68K_EMULATOR}")

set(CMAKE_FIND_ROOT_PATH /usr/m68k-linux-gnu)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
