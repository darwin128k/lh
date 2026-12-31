cmake_minimum_required(VERSION 3.13)
project(lh_ui LANGUAGES C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/component.cmake")
lh_require(core draw)

# lh_ui: the frame, the layouts and the controls, drawn with lh_draw. It names no
# operating system: input comes as data, and the clipboard through its contract.
set(LH_UI_SOURCES
        src/lh/ui/button.c
        src/lh/ui/checkbox.c
        src/lh/ui/dropdown.c
        src/lh/ui/frame.c
        src/lh/ui/grid.c
        src/lh/ui/group.c
        src/lh/ui/label.c
        src/lh/ui/layout.c
        src/lh/ui/list.c
        src/lh/ui/panel.c
        src/lh/ui/progress.c
        src/lh/ui/radio.c
        src/lh/ui/scene.c
        src/lh/ui/scroll.c
        src/lh/ui/slider.c
        src/lh/ui/spinbox.c
        src/lh/ui/tabs.c
        src/lh/ui/textarea.c
        src/lh/ui/textbox.c
        src/lh/ui/toggle.c
        src/lh/ui/widget.c
        src/lh/ui/wrap.c
        src/lh/ui/widget/api.c
)

lh_add_library(lh_ui ${LH_UI_SOURCES})
target_link_libraries(lh_ui PUBLIC lh_draw lh_core)

lh_component_tests(ui)
