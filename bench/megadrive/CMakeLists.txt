# Measurements on the Mega Drive (docs/design/drawing.md, step 6b), built as
# cartridges with lh_megadrive_add_rom (cmake/platform/megadrive/).
#
# The stands that wait for the beam share bench/megadrive/beam.c and the
# stands that draw the cards scene share bench/megadrive/scene.c: each is
# linked into every cartridge that calls it. The two stands that check the
# cards picture (compare and heap) share bench/megadrive/cards_expected.c for
# the same reason.

lh_megadrive_add_rom(dma ${CMAKE_CURRENT_SOURCE_DIR}/dma.c)
lh_megadrive_add_rom(compare ${CMAKE_CURRENT_SOURCE_DIR}/compare.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/cards_expected.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
lh_megadrive_add_rom(blend ${CMAKE_CURRENT_SOURCE_DIR}/blend.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c)
lh_megadrive_add_rom(ports ${CMAKE_CURRENT_SOURCE_DIR}/ports.c)
lh_megadrive_add_rom(label ${CMAKE_CURRENT_SOURCE_DIR}/label.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
lh_megadrive_add_rom(probe ${CMAKE_CURRENT_SOURCE_DIR}/probe.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
lh_megadrive_add_rom(fidelity ${CMAKE_CURRENT_SOURCE_DIR}/fidelity.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
lh_megadrive_add_rom(exact ${CMAKE_CURRENT_SOURCE_DIR}/exact.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
lh_megadrive_add_rom(exact_fast ${CMAKE_CURRENT_SOURCE_DIR}/exact_fast.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
lh_megadrive_add_rom(scroll ${CMAKE_CURRENT_SOURCE_DIR}/scroll.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
lh_megadrive_add_rom(heap ${CMAKE_CURRENT_SOURCE_DIR}/heap.c
        ${CMAKE_CURRENT_SOURCE_DIR}/beam.c
        ${CMAKE_CURRENT_SOURCE_DIR}/cards_expected.c
        ${CMAKE_CURRENT_SOURCE_DIR}/scene.c)
