# lh_draw: images, the display list, the raster and the fonts drawn by it, over
# lh_core. Drawing into memory only: windows belong to lh/os.
set(LH_DRAW_SOURCES
        ${LH_LIB_SRC_PATH}/core/draw/scalar.c
        ${LH_LIB_SRC_PATH}/core/draw/point.c
        ${LH_LIB_SRC_PATH}/core/draw/rect.c
        ${LH_LIB_SRC_PATH}/core/draw/command.c
        ${LH_LIB_SRC_PATH}/core/draw/image.c
        ${LH_LIB_SRC_PATH}/core/draw/image/scale.c
        ${LH_LIB_SRC_PATH}/core/draw/mask.c
        ${LH_LIB_SRC_PATH}/core/draw/chunk/header.c
        ${LH_LIB_SRC_PATH}/core/draw/canvas.c
        ${LH_LIB_SRC_PATH}/core/draw/state.c
        ${LH_LIB_SRC_PATH}/core/draw/reader.c
        ${LH_LIB_SRC_PATH}/core/draw/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/machine.c
        ${LH_LIB_SRC_PATH}/core/draw/color.c
        ${LH_LIB_SRC_PATH}/core/draw/span.c
        ${LH_LIB_SRC_PATH}/core/draw/target.c
        ${LH_LIB_SRC_PATH}/core/draw/target/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/palette.c
        ${LH_LIB_SRC_PATH}/core/draw/converter.c
        ${LH_LIB_SRC_PATH}/core/draw/converter/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/fill.c
        ${LH_LIB_SRC_PATH}/core/draw/fill/backend.c
        ${LH_LIB_SRC_PATH}/core/draw/bmp.c
        ${LH_LIB_SRC_PATH}/core/draw/jpeg/huffman.c
        ${LH_LIB_SRC_PATH}/core/draw/jpeg/bits.c
        ${LH_LIB_SRC_PATH}/core/draw/jpeg.c
        ${LH_LIB_SRC_PATH}/core/draw/pieces.c
        ${LH_LIB_SRC_PATH}/core/draw/occlusion.c
        ${LH_LIB_SRC_PATH}/core/draw/damage.c
        ${LH_LIB_SRC_PATH}/core/draw/raster.c

        ${LH_LIB_SRC_PATH}/core/font/range.c
        ${LH_LIB_SRC_PATH}/core/font/glyph.c
        ${LH_LIB_SRC_PATH}/core/font/ttf.c
        ${LH_LIB_SRC_PATH}/core/font.c
)

# PNG needs the deflate codec of lh_core (LH_LIBRARY_OPTION_COMPRESS).
if (LH_LIBRARY_OPTION_COMPRESS)
    list(APPEND LH_DRAW_SOURCES
            ${LH_LIB_SRC_PATH}/core/draw/image/decode.c
            ${LH_LIB_SRC_PATH}/core/draw/png.c
    )
endif ()

lh_add_library(lh_draw ${LH_DRAW_SOURCES})
target_link_libraries(lh_draw PUBLIC lh_core)
