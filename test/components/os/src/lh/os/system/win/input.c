#include <lh/core/input/event.h>
#include <lh/core/input/recognizer/config/defaults.h>
#include <lh/core/input/wheel.h>
#include <lh/core/size.h>
#include <lh/os/system/input.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* Backend-private (src/lh/os/system/win/input.h), so declared here: the test
   includes only the public tree. wParam is a UINT_PTR and lParam a LONG_PTR. */
lh_input_button_t
lh_os_system_win_input_button_of(lh_u32_t msg, lh_usize_t wparam);
lh_bool_t
lh_os_system_win_input_is_button_down(lh_u32_t msg);
lh_u32_t
lh_os_system_win_input_buttons_of(lh_usize_t wparam);
lh_bool_t
lh_os_system_win_input_is_repeat(lh_ssize_t lparam);
lh_void
lh_os_system_win_input_wheel_of(lh_u32_t msg, lh_usize_t wparam, lh_s32_t *dx, lh_s32_t *dy);
/* BOOL is an int and UINT an unsigned int. */
lh_u32_t
lh_os_system_win_input_wheel_lines_of(int got, unsigned int lines);
/* int is lh_int_t. */
lh_u32_t
lh_os_system_win_input_drag_slop_of(int cx, int cy);
lh_u32_t
lh_os_system_win_input_double_click_slop_of(int cx, int cy);
/* POINTER_INPUT_TYPE is a DWORD, an unsigned long; POINTER_FLAGS a UINT32. */
lh_input_device_kind_t
lh_os_system_win_input_device_kind_of_pointer_type(unsigned long type);
lh_u32_t
lh_os_system_win_input_pointer_flags_of(lh_usize_t wparam);
lh_input_kind_t
lh_os_system_win_input_pointer_kind_of(lh_u32_t msg, lh_u32_t flags);
lh_bool_t
lh_os_system_win_input_is_promoted_mouse(lh_ssize_t extra);
lh_input_device_kind_t
lh_os_system_win_input_device_kind_of_mouse(lh_ssize_t extra);

lh_void
os_system_win_input_each_button_message_names_its_button(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_button_of(0x0201U, 0U), lh_input_button_primary);
    lh_test_check_eq(test, lh_os_system_win_input_button_of(0x0205U, 0U),
                     lh_input_button_secondary);
    lh_test_check_eq(test, lh_os_system_win_input_button_of(0x0207U, 0U), lh_input_button_middle);
    /* XBUTTON1 in the high word. */
    lh_test_check_eq(test, lh_os_system_win_input_button_of(0x020BU, 0x00010000U),
                     lh_input_button_back);
    /* XBUTTON2 in the high word. */
    lh_test_check_eq(test, lh_os_system_win_input_button_of(0x020CU, 0x00020000U),
                     lh_input_button_forward);
    /* A move is about no button. */
    lh_test_check_eq(test, lh_os_system_win_input_button_of(0x0200U, 0U), lh_input_button_none);
    lh_test_check(test, lh_os_system_win_input_is_button_down(0x0204U));
    lh_test_check(test, !lh_os_system_win_input_is_button_down(0x0202U));
}

lh_void
os_system_win_input_the_mk_bits_read_as_buttons_held(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_buttons_of(0x0001U),
                     lh_input_button_to_mask(lh_input_button_primary));
    lh_test_check_eq(test, lh_os_system_win_input_buttons_of(0x0002U | 0x0010U),
                     lh_input_button_to_mask(lh_input_button_secondary) |
                         lh_input_button_to_mask(lh_input_button_middle));
    lh_test_check_eq(test, lh_os_system_win_input_buttons_of(0x0020U | 0x0040U),
                     lh_input_button_to_mask(lh_input_button_back) |
                         lh_input_button_to_mask(lh_input_button_forward));
    /* MK_SHIFT and MK_CONTROL are no buttons. */
    lh_test_check_eq(test, lh_os_system_win_input_buttons_of(0x0004U | 0x0008U), 0U);
}

lh_void
os_system_win_input_bit_30_is_a_repeat(lh_test_t *test)
{
    lh_test_check(test, !lh_os_system_win_input_is_repeat(0x00000001));
    lh_test_check(test, lh_os_system_win_input_is_repeat(0x40000001));
}

lh_void
os_system_win_input_the_wheels_count_up_and_left_positive(lh_test_t *test)
{
    lh_s32_t dx = 7;
    lh_s32_t dy = 7;

    lh_os_system_win_input_wheel_of(0x020AU, 0x00780000U, &dx, &dy);
    lh_test_check_eq(test, dx, 0);
    /* A notch up. */
    lh_test_check_eq(test, dy, 120);
    lh_os_system_win_input_wheel_of(0x020AU, 0xFF880000U, &dx, &dy);
    /* A notch down. */
    lh_test_check_eq(test, dy, -120);
    lh_os_system_win_input_wheel_of(0x020EU, 0x00780000U, &dx, &dy);
    /* Windows counts right positive, an event left. */
    lh_test_check_eq(test, dx, -120);
    lh_test_check_eq(test, dy, 0);
}

lh_void
os_system_win_input_a_failed_spi_call_reads_as_the_default_lines(lh_test_t *test)
{
    /* What the call left behind is not an answer. */
    lh_test_check_eq(test, lh_os_system_win_input_wheel_lines_of(0, 7U),
                     (lh_u32_t)LH_INPUT_WHEEL_LINES_DEFAULT);
    lh_test_check_eq(test, lh_os_system_win_input_wheel_lines_of(0, 0xFFFFFFFFU),
                     (lh_u32_t)LH_INPUT_WHEEL_LINES_DEFAULT);
}

lh_void
os_system_win_input_page_scroll_reads_as_a_page_of_lines(lh_test_t *test)
{
    /* WHEEL_PAGESCROLL is a page a notch, not four billion lines. */
    lh_test_check_eq(test, lh_os_system_win_input_wheel_lines_of(1, 0xFFFFFFFFU),
                     (lh_u32_t)LH_INPUT_WHEEL_LINES_PAGE);
}

lh_void
os_system_win_input_a_line_count_is_taken_as_it_is(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_wheel_lines_of(1, 3U), 3U);
    lh_test_check_eq(test, lh_os_system_win_input_wheel_lines_of(1, 1U), 1U);
    /* Wheel scrolling turned off. */
    lh_test_check_eq(test, lh_os_system_win_input_wheel_lines_of(1, 0U), 0U);
    /* Cut to the most by the step, not here. */
    lh_test_check_eq(test, lh_os_system_win_input_wheel_lines_of(1, 250U), 250U);
}

/* What this machine is set to is its own business; that the answer has been through
   lh_os_system_win_input_wheel_lines_of - no raw WHEEL_PAGESCROLL - is the kernel's. */
lh_void
os_system_win_input_the_system_answers_a_count_of_lines(lh_test_t *test)
{
    lh_test_check_ne(test, lh_os_system_input_get_wheel_lines(), 0xFFFFFFFFU);
}

/* SM_CXDRAG / SM_CYDRAG are pixels either side of the press: the larger is the slop. */
lh_void
os_system_win_input_the_drag_threshold_is_the_larger_side(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_drag_slop_of(4, 4), 4U);
    lh_test_check_eq(test, lh_os_system_win_input_drag_slop_of(3, 7), 7U);
    /* GetSystemMetrics answers 0 when it fails. */
    lh_test_check_eq(test, lh_os_system_win_input_drag_slop_of(0, 0),
                     (lh_u32_t)LH_INPUT_RECOGNIZER_SLOP_DEFAULT);
}

/* SM_CXDOUBLECLK x SM_CYDOUBLECLK is a rectangle centred on the first click: half its
   larger side is how far the second may land. */
lh_void
os_system_win_input_the_double_click_distance_is_half_the_rectangle(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_double_click_slop_of(4, 4), 2U);
    lh_test_check_eq(test, lh_os_system_win_input_double_click_slop_of(10, 6), 5U);
    lh_test_check_eq(test, lh_os_system_win_input_double_click_slop_of(0, 0),
                     (lh_u32_t)LH_INPUT_RECOGNIZER_DOUBLE_CLICK_SLOP_DEFAULT);
}

lh_void
os_system_win_input_the_system_answers_pointer_settings(lh_test_t *test)
{
    lh_test_check_gt(test, lh_os_system_input_get_drag_slop(), 0U);
    lh_test_check_gt(test, lh_os_system_input_get_double_click_ms(), 0U);
}

/* PT_POINTER 1, PT_TOUCH 2, PT_PEN 3, PT_MOUSE 4, PT_TOUCHPAD 5. */
lh_void
os_system_win_input_each_pointer_type_names_its_device(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_pointer_type(2UL),
                     lh_input_device_kind_touch);
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_pointer_type(3UL),
                     lh_input_device_kind_pen);
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_pointer_type(4UL),
                     lh_input_device_kind_mouse);
    /* A touchpad is the mouse. */
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_pointer_type(5UL),
                     lh_input_device_kind_mouse);
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_pointer_type(1UL),
                     lh_input_device_kind_none);
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_pointer_type(0UL),
                     lh_input_device_kind_none);
}

/* WM_POINTERUPDATE 0x0245, DOWN 0x0246, UP 0x0247, CAPTURECHANGED 0x024C. */
lh_void
os_system_win_input_each_pointer_message_names_its_event(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_pointer_kind_of(0x0246U, 0x0004U),
                     lh_input_kind_pointer_down);
    lh_test_check_eq(test, lh_os_system_win_input_pointer_kind_of(0x0245U, 0x0004U),
                     lh_input_kind_pointer_move);
    lh_test_check_eq(test, lh_os_system_win_input_pointer_kind_of(0x0247U, 0U),
                     lh_input_kind_pointer_up);
    /* The window lost the contact. */
    lh_test_check_eq(test, lh_os_system_win_input_pointer_kind_of(0x024CU, 0U),
                     lh_input_kind_pointer_cancel);
    /* WM_MOUSEMOVE is no pointer message. */
    lh_test_check_eq(test, lh_os_system_win_input_pointer_kind_of(0x0200U, 0U), lh_input_kind_none);
}

lh_void
os_system_win_input_a_cancelled_contact_is_a_cancel_whatever_the_message(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_pointer_kind_of(0x0247U, 0x00008000U),
                     lh_input_kind_pointer_cancel);
    lh_test_check_eq(test, lh_os_system_win_input_pointer_kind_of(0x0245U, 0x00008004U),
                     lh_input_kind_pointer_cancel);
}

/* The id is the low word of wParam, the flags its high word. */
lh_void
os_system_win_input_the_pointer_flags_are_the_high_word(lh_test_t *test)
{
    lh_test_check_eq(test, lh_os_system_win_input_pointer_flags_of(0x80040123U), 0x8004U);
    lh_test_check_eq(test, lh_os_system_win_input_pointer_flags_of(0x00000123U), 0U);
}

/* MI_WP_SIGNATURE 0xFF515700 in the top three bytes; 0x80 of the low byte is touch. */
lh_void
os_system_win_input_a_mouse_message_made_of_a_contact_is_told_apart(lh_test_t *test)
{
    lh_test_check(test, lh_os_system_win_input_is_promoted_mouse((lh_ssize_t)0xFF515780U));
    lh_test_check(test, lh_os_system_win_input_is_promoted_mouse((lh_ssize_t)0xFF515701U));
    lh_test_check(test, !lh_os_system_win_input_is_promoted_mouse(0));
    lh_test_check(test, !lh_os_system_win_input_is_promoted_mouse((lh_ssize_t)0xFF515600U));
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_mouse((lh_ssize_t)0xFF515780U),
                     lh_input_device_kind_touch);
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_mouse((lh_ssize_t)0xFF515701U),
                     lh_input_device_kind_pen);
    lh_test_check_eq(test, lh_os_system_win_input_device_kind_of_mouse(0),
                     lh_input_device_kind_mouse);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_system_win_input, each_button_message_names_its_button),
    lh_test_entry_of(os_system_win_input, the_mk_bits_read_as_buttons_held),
    lh_test_entry_of(os_system_win_input, bit_30_is_a_repeat),
    lh_test_entry_of(os_system_win_input, the_wheels_count_up_and_left_positive),
    lh_test_entry_of(os_system_win_input, a_failed_spi_call_reads_as_the_default_lines),
    lh_test_entry_of(os_system_win_input, page_scroll_reads_as_a_page_of_lines),
    lh_test_entry_of(os_system_win_input, a_line_count_is_taken_as_it_is),
    lh_test_entry_of(os_system_win_input, the_system_answers_a_count_of_lines),
    lh_test_entry_of(os_system_win_input, the_drag_threshold_is_the_larger_side),
    lh_test_entry_of(os_system_win_input, the_double_click_distance_is_half_the_rectangle),
    lh_test_entry_of(os_system_win_input, the_system_answers_pointer_settings),
    lh_test_entry_of(os_system_win_input, each_pointer_type_names_its_device),
    lh_test_entry_of(os_system_win_input, each_pointer_message_names_its_event),
    lh_test_entry_of(os_system_win_input, a_cancelled_contact_is_a_cancel_whatever_the_message),
    lh_test_entry_of(os_system_win_input, the_pointer_flags_are_the_high_word),
    lh_test_entry_of(os_system_win_input, a_mouse_message_made_of_a_contact_is_told_apart),
};

const lh_test_list_t lh_os_system_win_input_tests = lh_test_list_initializer(entries);
