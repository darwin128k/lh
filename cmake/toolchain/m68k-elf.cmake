# Cross-compile LH for a Sega Mega Drive cartridge: the plain 68000, no OS.
#
#   cmake --preset megadrive          (CMakePresets.json: these options)
#   cmake --build --preset megadrive
#
# The compiler is m68k-elf GCC whose libgcc is built for the 68000: binutils
# and a C-only GCC configured with --target=m68k-elf --with-cpu=68000
# --disable-multilib --without-headers, built from the GNU sources (no C
# library is needed). A distribution's m68k-linux-gnu GCC compiles for the
# 68000 with -m68000, but its libgcc is built for the 68020: its __divsi3 calls
# through bsr.l, which a 68000 does not have, so a cartridge crashes on its
# first division. That compiler stays for the tests (m68k-linux.cmake).
#
# The 68000 has no atomic read-modify-write besides TAS, hence ATOMIC=CRITICAL;
# no FPU, hence REAL=NONE; no thread-local storage and a fixed address, hence
# THREAD_LOCAL and position-independent code OFF. There is no C library, hence
# -ffreestanding. Cartridges are made with cmake/platform/megadrive/.
# Set LH_M68K_TOOLCHAIN_DIR when the compiler is not in ~/toolchains/m68k-elf/bin.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR m68k)

set(LH_M68K_TOOLCHAIN_DIR "$ENV{HOME}/toolchains/m68k-elf/bin" CACHE PATH
        "Directory of m68k-elf-gcc (empty: PATH)")
if (LH_M68K_TOOLCHAIN_DIR)
    set(_lh_m68k_prefix "${LH_M68K_TOOLCHAIN_DIR}/")
else ()
    set(_lh_m68k_prefix "")
endif ()

set(CMAKE_C_COMPILER "${_lh_m68k_prefix}m68k-elf-gcc")
set(CMAKE_ASM_COMPILER "${_lh_m68k_prefix}m68k-elf-gcc")
set(CMAKE_AR "${_lh_m68k_prefix}m68k-elf-ar" CACHE FILEPATH "")
set(CMAKE_RANLIB "${_lh_m68k_prefix}m68k-elf-ranlib" CACHE FILEPATH "")

# No OS to link a test executable against: try_compile builds a static library.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# -g in every configuration: the debug information stays in the .elf for gdb
# and changes no code; the cartridge image (.bin) holds none of it.
set(CMAKE_C_FLAGS_INIT "-m68000 -ffreestanding -ffunction-sections -fdata-sections -g")
set(CMAKE_ASM_FLAGS_INIT "-m68000")

# No C library: a program links only what it names (lh, libgcc) and brings
# its own startup (cmake/platform/megadrive/crt0.s). CMake's own link checks
# (check_ipo_supported) link this way too, so they pass.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-nostdlib")
