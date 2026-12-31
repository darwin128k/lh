/**
 * @file buttons.h
 * @brief Button presets for ::lh_os_dialog_message: ::lh_os_dialog_buttons_t.
 */

#ifndef LH_OS_DIALOG_BUTTONS_H
#define LH_OS_DIALOG_BUTTONS_H

/**
 * @enum lh_os_dialog_buttons
 * @brief Button combination shown in a message/confirmation dialog.
 */
typedef enum lh_os_dialog_buttons
{
    /** Single `OK` acknowledgment button. */
    lh_os_dialog_buttons_ok = 0,
    /** `OK` and `Cancel` buttons. */
    lh_os_dialog_buttons_ok_cancel = 1,
    /** `Yes` and `No` buttons. */
    lh_os_dialog_buttons_yes_no = 2,
    /** `Yes`, `No`, and `Cancel` buttons. */
    lh_os_dialog_buttons_yes_no_cancel = 3
} lh_os_dialog_buttons_t; /**< Button preset for a message dialog. */

#endif /* LH_OS_DIALOG_BUTTONS_H */
