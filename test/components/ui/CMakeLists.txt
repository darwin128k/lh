# Tests of lh_ui, linked against it and what it stands on (test/CMakeLists.txt).

# lh/ui: the first host slice harness. It is not an engine and adds no core API:
# one screen from rects, alpha, clip and translate, played by the core machine
# into a memory target. Its job is to prove the core can compose a screen and
# replay it deterministically before components/layout/font work starts.
lh_add_test_core(lh_test_ui_slice
        src/lh/ui/slice.c
)

lh_add_test_core(lh_test_ui_button
        src/lh/ui/button.c
)

lh_add_test_core(lh_test_ui_checkbox
        src/lh/ui/checkbox.c
)

lh_add_test_core(lh_test_ui_dropdown
        src/lh/ui/dropdown.c
)

lh_add_test_core(lh_test_ui_frame
        src/lh/ui/frame.c
)

lh_add_test_core(lh_test_ui_grid
        src/lh/ui/grid.c
)

lh_add_test_core(lh_test_ui_label
        src/lh/ui/label.c
)

lh_add_test_core(lh_test_ui_layout
        src/lh/ui/layout.c
)

lh_add_test_core(lh_test_ui_list
        src/lh/ui/list.c
)

lh_add_test_core(lh_test_ui_panel
        src/lh/ui/panel.c
)

lh_add_test_core(lh_test_ui_progress
        src/lh/ui/progress.c
)

lh_add_test_core(lh_test_ui_radio
        src/lh/ui/radio.c
)

lh_add_test_core(lh_test_ui_scene
        src/lh/ui/scene.c
)

lh_add_test_core(lh_test_ui_scroll
        src/lh/ui/scroll.c
)

lh_add_test_core(lh_test_ui_slider
        src/lh/ui/slider.c
)

lh_add_test_core(lh_test_ui_spinbox
        src/lh/ui/spinbox.c
)

lh_add_test_core(lh_test_ui_tabs
        src/lh/ui/tabs.c
)

lh_add_test_core(lh_test_ui_textarea
        src/lh/ui/textarea.c
)

lh_add_test_core(lh_test_ui_textbox
        src/lh/ui/textbox.c
)

lh_add_test_core(lh_test_ui_toggle
        src/lh/ui/toggle.c
)

lh_add_test_core(lh_test_ui_widget
        src/lh/ui/widget.c
)

lh_add_test_core(lh_test_ui_wrap
        src/lh/ui/wrap.c
)

lh_check_test_sources()
