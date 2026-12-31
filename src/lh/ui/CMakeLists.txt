# lh_ui: the frame, the layouts and the controls, drawn with lh_draw. It stands over
# lh_os because a text area takes the clipboard, whose contract is there.
set(LH_UI_SOURCES
        ${LH_LIB_SRC_PATH}/ui/button.c
        ${LH_LIB_SRC_PATH}/ui/checkbox.c
        ${LH_LIB_SRC_PATH}/ui/dropdown.c
        ${LH_LIB_SRC_PATH}/ui/frame.c
        ${LH_LIB_SRC_PATH}/ui/grid.c
        ${LH_LIB_SRC_PATH}/ui/group.c
        ${LH_LIB_SRC_PATH}/ui/label.c
        ${LH_LIB_SRC_PATH}/ui/layout.c
        ${LH_LIB_SRC_PATH}/ui/list.c
        ${LH_LIB_SRC_PATH}/ui/panel.c
        ${LH_LIB_SRC_PATH}/ui/progress.c
        ${LH_LIB_SRC_PATH}/ui/radio.c
        ${LH_LIB_SRC_PATH}/ui/scene.c
        ${LH_LIB_SRC_PATH}/ui/scroll.c
        ${LH_LIB_SRC_PATH}/ui/slider.c
        ${LH_LIB_SRC_PATH}/ui/spinbox.c
        ${LH_LIB_SRC_PATH}/ui/tabs.c
        ${LH_LIB_SRC_PATH}/ui/textarea.c
        ${LH_LIB_SRC_PATH}/ui/textbox.c
        ${LH_LIB_SRC_PATH}/ui/toggle.c
        ${LH_LIB_SRC_PATH}/ui/widget.c
        ${LH_LIB_SRC_PATH}/ui/wrap.c
        ${LH_LIB_SRC_PATH}/ui/widget/api.c
)

lh_add_library(lh_ui ${LH_UI_SOURCES})
target_link_libraries(lh_ui PUBLIC lh_os lh_draw lh_core)
