# Cross-compile LH for Sega Mega Drive / Genesis (Motorola 68000, no OS)
# (m68k-elf GCC, such as SGDK's bundled GCC 13.2 in C:/sgdk/bin).
#
#   cmake -S . -B build-md -G Ninja \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/m68k-megadrive.cmake \
#         -DCMAKE_BUILD_TYPE=Release \
#         -DLH_LIBRARY_OPTION_OS=OFF -DLH_LIBRARY_OPTION_ATOMIC=CRITICAL \
#         -DLH_LIBRARY_OPTION_REAL=NONE -DLH_LIBRARY_OPTION_THREAD_LOCAL=OFF \
#         -DLH_LIBRARY_OPTION_COMPRESS=OFF -DLH_LIBRARY_OPTION_FONT_ROBOTO=OFF \
#         -DLH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT=NONE \
#         -DLH_LIBRARY_OPTION_STR_CASE_MAP_USE_TABLE=OFF \
#         -DLH_LIBRARY_OPTION_WSTR_CASE_MAP_USE_TABLE=OFF \
#         -DLH_POSITION_INDEPENDENT_CODE=OFF -DLH_BUILD_TESTS=OFF -DLH_BUILD_DOCS=OFF
#   cmake --build build-md --target lh
#
# The 68000 has no OS, no atomic CAS, no FPU, no TLS, 64 KB of Work RAM and
# runs from ROM at a fixed address. Set LH_M68K_TOOLCHAIN_DIR when the compiler
# is not on PATH (defaults to C:/sgdk/bin if present), and
# LH_M68K_TOOLCHAIN_PREFIX (empty for SGDK's gcc.exe, "m68k-elf-" otherwise).

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR m68k)

set(LH_M68K_TOOLCHAIN_DIR "" CACHE PATH "Directory of the m68k GCC toolchain (empty: auto-detect PATH or C:/sgdk/bin)")
set(LH_M68K_TOOLCHAIN_PREFIX "" CACHE STRING "Compiler prefix (e.g. m68k-elf-, m68k-linux-gnu-, or empty for SGDK gcc.exe)")

if (LH_M68K_TOOLCHAIN_DIR)
    set(_lh_m68k_dir "${LH_M68K_TOOLCHAIN_DIR}")
elseif (CMAKE_HOST_WIN32 AND EXISTS "C:/sgdk/bin/gcc.exe")
    set(_lh_m68k_dir "C:/sgdk/bin")
elseif (NOT CMAKE_HOST_WIN32 AND EXISTS "/opt/marsdev/mars/m68k-elf/bin/m68k-elf-gcc")
    set(_lh_m68k_dir "/opt/marsdev/mars/m68k-elf/bin")
else ()
    set(_lh_m68k_dir "")
endif ()

if (LH_M68K_TOOLCHAIN_PREFIX)
    set(_lh_m68k_prefix "${LH_M68K_TOOLCHAIN_PREFIX}")
elseif (_lh_m68k_dir AND EXISTS "${_lh_m68k_dir}/gcc.exe")
    set(_lh_m68k_prefix "")
else ()
    find_program(_lh_m68k_elf NAMES m68k-elf-gcc PATHS "${_lh_m68k_dir}")
    if (_lh_m68k_elf)
        set(_lh_m68k_prefix "m68k-elf-")
    else ()
        set(_lh_m68k_prefix "m68k-linux-gnu-")
    endif ()
endif ()

if (_lh_m68k_dir)
    set(_lh_m68k_base "${_lh_m68k_dir}/${_lh_m68k_prefix}")
else ()
    set(_lh_m68k_base "${_lh_m68k_prefix}")
endif ()

if (CMAKE_HOST_WIN32)
    set(_lh_m68k_suffix ".exe")
else ()
    set(_lh_m68k_suffix "")
endif ()

set(CMAKE_C_COMPILER "${_lh_m68k_base}gcc${_lh_m68k_suffix}")
set(CMAKE_ASM_COMPILER "${_lh_m68k_base}gcc${_lh_m68k_suffix}")
if (EXISTS "${_lh_m68k_base}gcc-ar${_lh_m68k_suffix}")
    set(CMAKE_AR "${_lh_m68k_base}gcc-ar${_lh_m68k_suffix}" CACHE FILEPATH "Archiver")
elseif (EXISTS "${_lh_m68k_base}ar${_lh_m68k_suffix}" OR NOT _lh_m68k_dir)
    set(CMAKE_AR "${_lh_m68k_base}ar${_lh_m68k_suffix}" CACHE FILEPATH "Archiver")
endif ()
if (EXISTS "${_lh_m68k_base}gcc-ranlib${_lh_m68k_suffix}")
    set(CMAKE_RANLIB "${_lh_m68k_base}gcc-ranlib${_lh_m68k_suffix}" CACHE FILEPATH "Ranlib")
elseif (EXISTS "${_lh_m68k_base}ranlib${_lh_m68k_suffix}" OR NOT _lh_m68k_dir)
    set(CMAKE_RANLIB "${_lh_m68k_base}ranlib${_lh_m68k_suffix}" CACHE FILEPATH "Ranlib")
endif ()
set(CMAKE_OBJCOPY "${_lh_m68k_base}objcopy${_lh_m68k_suffix}" CACHE FILEPATH "Objcopy")
set(CMAKE_SIZE "${_lh_m68k_base}size${_lh_m68k_suffix}" CACHE FILEPATH "Size")

# No OS to link a test executable against: try_compile builds a static library.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

if (_lh_m68k_dir AND EXISTS "${_lh_m68k_dir}/cc1${_lh_m68k_suffix}")
    set(_lh_m68k_exec_flag "-B${_lh_m68k_dir}/ ")
else ()
    set(_lh_m68k_exec_flag "")
endif ()

set(CMAKE_C_FLAGS_INIT "${_lh_m68k_exec_flag}-m68000 -ffreestanding -ffunction-sections -fdata-sections -fno-builtin")
set(CMAKE_ASM_FLAGS_INIT "${_lh_m68k_exec_flag}-m68000")
