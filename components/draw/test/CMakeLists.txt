# Tests of lh_draw, linked against it and what it stands on (test/CMakeLists.txt).

# lh/core/draw: the display list format, the canvas that records it, the reader, the machine.
# PNG and the detection of a picture's format need the codec of lh/core/compress.
set(LH_TEST_DRAW_SOURCES
        src/lh/core/memory/arena.cpp
        src/lh/core/draw/scalar.cpp
        src/lh/core/draw/point.cpp
        src/lh/core/draw/rect.cpp
        src/lh/core/draw/command.cpp
        src/lh/core/draw/blit.cpp
        src/lh/core/draw/chunk/header.cpp
        src/lh/core/draw/canvas.cpp
        src/lh/core/draw/state.cpp
        src/lh/core/draw/reader.cpp
        src/lh/core/draw/backend.cpp
        src/lh/core/draw/machine.cpp
        src/lh/core/draw/color.cpp
        src/lh/core/draw/span.cpp
        src/lh/core/draw/target.cpp
        src/lh/core/draw/image_scale.cpp
        src/lh/core/draw/target/backend.cpp
        src/lh/core/draw/palette.cpp
        src/lh/core/draw/converter.cpp
        src/lh/core/draw/converter/backend.cpp
        src/lh/core/draw/fill.cpp
        src/lh/core/draw/fill/backend.cpp
        src/lh/core/draw/bmp.cpp
        src/lh/core/draw/jpeg.cpp
        src/lh/core/draw/pieces.cpp
        src/lh/core/draw/occlusion.cpp
        src/lh/core/draw/damage.cpp
        src/lh/core/draw/raster.cpp
)
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_TEST_DRAW_SOURCES
            src/lh/core/draw/image_decode.cpp
            src/lh/core/draw/png.cpp)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            src/lh/core/draw/image_decode.cpp
            src/lh/core/draw/png.cpp)
endif ()
lh_add_test_core(lh_test_draw ${LH_TEST_DRAW_SOURCES})

lh_add_test_core(lh_test_draw_blit
        src/lh/core/draw/blit.cpp)

lh_add_test_core(lh_test_draw_blit_mask
        src/lh/core/draw/blit_mask.cpp)

lh_add_test_core(lh_test_draw_fill_round
        src/lh/core/draw/fill_round.cpp)

lh_add_test_core(lh_test_draw_border
        src/lh/core/draw/border.cpp)

lh_add_test_core(lh_test_font
        src/lh/core/font.cpp)

lh_add_test_core(lh_test_font_ttf
        src/lh/core/font/ttf.cpp)

lh_check_test_sources()
