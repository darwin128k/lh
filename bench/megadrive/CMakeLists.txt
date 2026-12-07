# Measurements on the Mega Drive (docs/design/drawing.md, step 6b), built as
# cartridges with lh_megadrive_add_rom (cmake/platform/megadrive/).

lh_megadrive_add_rom(dma ${CMAKE_CURRENT_SOURCE_DIR}/dma.c)
lh_megadrive_add_rom(compare ${CMAKE_CURRENT_SOURCE_DIR}/compare.c)
lh_megadrive_add_rom(blend ${CMAKE_CURRENT_SOURCE_DIR}/blend.c)
lh_megadrive_add_rom(ports ${CMAKE_CURRENT_SOURCE_DIR}/ports.c)
