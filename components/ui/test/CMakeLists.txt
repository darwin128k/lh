# Tests of lh_ui, linked against it and what it stands on (test/CMakeLists.txt).

# lh/ui: the first host slice harness. It is not an engine and adds no core API:
# one screen from rects, alpha, clip and translate, played by the core machine
# into a memory target. Its job is to prove the core can compose a screen and
# replay it deterministically before components/layout/font work starts.
lh_add_test_core(lh_test_ui_slice
        src/lh/ui/slice.cpp
)

lh_add_test_core(lh_test_ui_button
        src/lh/ui/button.cpp
)

lh_add_test_core(lh_test_ui_checkbox
        src/lh/ui/checkbox.cpp
)

lh_add_test_core(lh_test_ui_dropdown
        src/lh/ui/dropdown.cpp
)

lh_add_test_core(lh_test_ui_frame
        src/lh/ui/frame.cpp
)

lh_add_test_core(lh_test_ui_grid
        src/lh/ui/grid.cpp
)

lh_add_test_core(lh_test_ui_label
        src/lh/ui/label.cpp
)

lh_add_test_core(lh_test_ui_layout
        src/lh/ui/layout.cpp
)

lh_add_test_core(lh_test_ui_list
        src/lh/ui/list.cpp
)

lh_add_test_core(lh_test_ui_panel
        src/lh/ui/panel.cpp
)

lh_add_test_core(lh_test_ui_progress
        src/lh/ui/progress.cpp
)

lh_add_test_core(lh_test_ui_radio
        src/lh/ui/radio.cpp
)

lh_add_test_core(lh_test_ui_scene
        src/lh/ui/scene.cpp
)

lh_add_test_core(lh_test_ui_scroll
        src/lh/ui/scroll.cpp
)

lh_add_test_core(lh_test_ui_slider
        src/lh/ui/slider.cpp
)

lh_add_test_core(lh_test_ui_spinbox
        src/lh/ui/spinbox.cpp
)

lh_add_test_core(lh_test_ui_tabs
        src/lh/ui/tabs.cpp
)

lh_add_test_core(lh_test_ui_textarea
        src/lh/ui/textarea.cpp
)

lh_add_test_core(lh_test_ui_textbox
        src/lh/ui/textbox.cpp
)

lh_add_test_core(lh_test_ui_toggle
        src/lh/ui/toggle.cpp
)

lh_add_test_core(lh_test_ui_widget
        src/lh/ui/widget.cpp
)

lh_add_test_core(lh_test_ui_wrap
        src/lh/ui/wrap.cpp
)

lh_check_test_sources()
