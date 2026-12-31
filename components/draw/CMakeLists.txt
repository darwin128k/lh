cmake_minimum_required(VERSION 3.13)
project(lh_draw LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")
lh_require(core)

# lh_draw: images, the display list, the raster and the fonts drawn by it, over
# lh_core. Drawing into memory only: windows belong to lh/os.
set(LH_DRAW_SOURCES
        src/lh/core/draw/scalar.c
        src/lh/core/draw/point.c
        src/lh/core/draw/rect.c
        src/lh/core/draw/command.c
        src/lh/core/draw/image.c
        src/lh/core/draw/image/scale.c
        src/lh/core/draw/mask.c
        src/lh/core/draw/chunk/header.c
        src/lh/core/draw/canvas.c
        src/lh/core/draw/state.c
        src/lh/core/draw/reader.c
        src/lh/core/draw/backend.c
        src/lh/core/draw/machine.c
        src/lh/core/draw/color.c
        src/lh/core/draw/span.c
        src/lh/core/draw/target.c
        src/lh/core/draw/target/backend.c
        src/lh/core/draw/palette.c
        src/lh/core/draw/converter.c
        src/lh/core/draw/converter/backend.c
        src/lh/core/draw/fill.c
        src/lh/core/draw/fill/backend.c
        src/lh/core/draw/bmp.c
        src/lh/core/draw/jpeg/huffman.c
        src/lh/core/draw/jpeg/bits.c
        src/lh/core/draw/jpeg.c
        src/lh/core/draw/pieces.c
        src/lh/core/draw/occlusion.c
        src/lh/core/draw/damage.c
        src/lh/core/draw/raster.c

        src/lh/core/font/range.c
        src/lh/core/font/glyph.c
        src/lh/core/font/ttf.c
        src/lh/core/font.c
)

# PNG needs the deflate codec of lh_core (LH_LIBRARY_OPTION_COMPRESS).
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_DRAW_SOURCES
            src/lh/core/draw/image/decode.c
            src/lh/core/draw/png.c
    )
endif ()

lh_add_library(lh_draw ${LH_DRAW_SOURCES})
target_link_libraries(lh_draw PUBLIC lh_core)

lh_component_tests(draw)
