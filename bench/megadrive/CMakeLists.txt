# Measurements on the Mega Drive (docs/design/drawing.md, step 6b), built as
# cartridges with lh_megadrive_add_rom (cmake/platform/megadrive/).

lh_megadrive_add_rom(dma ${CMAKE_CURRENT_SOURCE_DIR}/dma.c)
lh_megadrive_add_rom(cards ${CMAKE_CURRENT_SOURCE_DIR}/cards.c)
