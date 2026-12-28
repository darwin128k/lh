/**
 * @file choice.h
 * @brief User response from ::lh_os_dialog_message: ::lh_os_dialog_choice_t.
 */

#ifndef LH_OS_DIALOG_CHOICE_H
#define LH_OS_DIALOG_CHOICE_H

/**
 * @enum lh_os_dialog_choice
 * @brief Which button the user pressed in a message/confirmation dialog.
 */
typedef enum lh_os_dialog_choice
{
    /** No backend installed, slot missing, or dialog failed to open. */
    lh_os_dialog_choice_none = 0,
    /** User pressed `OK`. */
    lh_os_dialog_choice_ok = 1,
    /** User pressed `Yes`. */
    lh_os_dialog_choice_yes = 2,
    /** User pressed `No`. */
    lh_os_dialog_choice_no = 3,
    /** User pressed `Cancel` or dismissed the dialog. */
    lh_os_dialog_choice_cancel = 4
} lh_os_dialog_choice_t; /**< Outcome of a message dialog. */

#endif /* LH_OS_DIALOG_CHOICE_H */
