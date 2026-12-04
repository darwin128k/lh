# Making Sega Mega Drive cartridges from lh: lh_megadrive_add_rom().
#
# Included by the top-level CMakeLists.txt when LH_PLATFORM is "megadrive"
# (the "megadrive" preset), after the lh target exists. The compiler is the
# m68k-elf one (cmake/toolchain/m68k-elf.cmake).
#
# A cartridge is a program linked with this directory's startup (crt0.s:
# vectors, header, reset code, then main()) at the addresses of rom.ld, and
# turned into a raw image the console and the emulators load:
#
#   lh_megadrive_add_rom(dma ${CMAKE_CURRENT_SOURCE_DIR}/dma.c)
#
# builds dma.elf (with symbols, for gdb) and dma.bin (the cartridge) next to
# each other in the current binary directory.

enable_language(ASM)

set(LH_MEGADRIVE_PLATFORM_DIR "${CMAKE_CURRENT_LIST_DIR}")

find_program(LH_M68K_OBJCOPY m68k-elf-objcopy HINTS "${LH_M68K_TOOLCHAIN_DIR}" REQUIRED)

# The piece a cartridge draws at a time (lh/core/draw/pieces.h): its tiles sit
# in RAM until DMA sends them to VRAM. 320x8 is one row of tiles (1280 bytes);
# 8x8 one tile; 320x224 the whole screen (35 KB of the 64 KB of RAM). Both in
# pixels, multiples of 8, at most the screen. Every cartridge gets them as
# LH_MEGADRIVE_PIECE_WIDTH / LH_MEGADRIVE_PIECE_HEIGHT.
set(LH_MEGADRIVE_PIECE_WIDTH "320" CACHE STRING "Pixels across a drawing piece (8..320, multiple of 8)")
set(LH_MEGADRIVE_PIECE_HEIGHT "8" CACHE STRING "Pixels down a drawing piece (8..224, multiple of 8)")
foreach (side WIDTH:320 HEIGHT:224)
    string(REPLACE ":" ";" side "${side}")
    list(GET side 0 name)
    list(GET side 1 most)
    set(value "${LH_MEGADRIVE_PIECE_${name}}")
    if (NOT value MATCHES "^[0-9]+$")
        message(FATAL_ERROR "LH_MEGADRIVE_PIECE_${name} must be a number (got '${value}')")
    endif ()
    math(EXPR rest "${value} % 8")
    if (value LESS 8 OR value GREATER most OR NOT rest EQUAL 0)
        message(FATAL_ERROR "LH_MEGADRIVE_PIECE_${name} must be a multiple of 8 from 8 to ${most} (got ${value})")
    endif ()
endforeach ()

function(lh_megadrive_add_rom name)
    # crt0.s is the startup, memory.c the C runtime: a freestanding build has no
    # libc, and the compiler calls memcpy / memmove / memset / memcmp by their
    # standard names (see cmake/platform/megadrive/memory.c).
    add_executable(${name} "${LH_MEGADRIVE_PLATFORM_DIR}/crt0.s"
            "${LH_MEGADRIVE_PLATFORM_DIR}/memory.c" ${ARGN})
    set_target_properties(${name} PROPERTIES SUFFIX ".elf")
    # With lh's archive in LTO form (Release, LH_LIBRARY_OPTION_LTO), the
    # cartridge links with LTO too: lh's small bricks inline into the program.
    if (LH_IPO_SUPPORTED)
        set_property(TARGET ${name} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif ()
    # lh's own platform headers (lh/os/system/megadrive/) sit under src/.
    target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(${name} PRIVATE lh gcc)
    target_compile_definitions(${name} PRIVATE
            LH_MEGADRIVE_PIECE_WIDTH=${LH_MEGADRIVE_PIECE_WIDTH}
            LH_MEGADRIVE_PIECE_HEIGHT=${LH_MEGADRIVE_PIECE_HEIGHT})
    target_link_options(${name} PRIVATE
            -T "${LH_MEGADRIVE_PLATFORM_DIR}/rom.ld" -Wl,--gc-sections)
    set_property(TARGET ${name} APPEND PROPERTY
            LINK_DEPENDS "${LH_MEGADRIVE_PLATFORM_DIR}/rom.ld")
    add_custom_command(TARGET ${name} POST_BUILD
            COMMAND "${LH_M68K_OBJCOPY}" -O binary "$<TARGET_FILE:${name}>"
                    "$<TARGET_FILE_DIR:${name}>/${name}.bin"
            COMMENT "Cartridge image ${name}.bin")
endfunction()
