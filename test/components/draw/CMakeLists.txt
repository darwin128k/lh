# Tests of lh_draw, linked against it and what it stands on (test/CMakeLists.txt).

# lh/core/draw: the display list format, the canvas that records it, the reader, the machine.
# PNG and the detection of a picture's format need the codec of lh/core/compress.
set(LH_TEST_DRAW_SOURCES
        src/lh/core/memory/arena.c
        src/lh/core/draw/scalar.c
        src/lh/core/draw/point.c
        src/lh/core/draw/rect.c
        src/lh/core/draw/command.c
        src/lh/core/draw/blit.c
        src/lh/core/draw/chunk/header.c
        src/lh/core/draw/canvas.c
        src/lh/core/draw/state.c
        src/lh/core/draw/reader.c
        src/lh/core/draw/backend.c
        src/lh/core/draw/machine.c
        src/lh/core/draw/color.c
        src/lh/core/draw/span.c
        src/lh/core/draw/target.c
        src/lh/core/draw/image/scale.c
        src/lh/core/draw/target/backend.c
        src/lh/core/draw/palette.c
        src/lh/core/draw/converter.c
        src/lh/core/draw/converter/backend.c
        src/lh/core/draw/fill.c
        src/lh/core/draw/fill/backend.c
        src/lh/core/draw/bmp.c
        src/lh/core/draw/jpeg.c
        src/lh/core/draw/pieces.c
        src/lh/core/draw/occlusion.c
        src/lh/core/draw/damage.c
        src/lh/core/draw/raster.c
)
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_TEST_DRAW_SOURCES
            src/lh/core/draw/image/decode.c
            src/lh/core/draw/png.c)
else ()
    list(APPEND LH_TEST_OPTION_OFF_SOURCES
            src/lh/core/draw/image/decode.c
            src/lh/core/draw/png.c)
endif ()
lh_add_test_core(lh_test_draw ${LH_TEST_DRAW_SOURCES})

lh_add_test_core(lh_test_draw_blit
        src/lh/core/draw/blit.c)

lh_add_test_core(lh_test_draw_blit_mask
        src/lh/core/draw/blit_mask.c)

lh_add_test_core(lh_test_draw_fill_round
        src/lh/core/draw/fill_round.c)

lh_add_test_core(lh_test_draw_border
        src/lh/core/draw/border.c)

lh_add_test_core(lh_test_font
        src/lh/core/font.c)

lh_add_test_core(lh_test_font_ttf
        src/lh/core/font/ttf.c)

lh_check_test_sources()
