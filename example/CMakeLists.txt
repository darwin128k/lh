# Small programs showing lh at work.

# ui_window.c: a window with an lh/ui scene drawn by the software painter in Roboto.
# It needs the OS and its window system, the interface and the baked font.
if (LH_LIBRARY_OPTION_OS AND LH_LIBRARY_OPTION_OS_WINDOW AND LH_LIBRARY_OPTION_UI AND
        LH_LIBRARY_OPTION_FONT_ROBOTO)
    add_executable(lh_example_ui_window ui_window.c)
    target_link_libraries(lh_example_ui_window PRIVATE lh)
endif ()
