/**
 * @file channel.h
 * @brief Which of the three streams a program starts with.
 */

#ifndef LH_OS_TERMINAL_CHANNEL_H
#define LH_OS_TERMINAL_CHANNEL_H

/**
 * @brief The stream; the values are the POSIX descriptors.
 */
typedef enum lh_os_terminal_channel
{
    lh_os_terminal_channel_input = 0,
    lh_os_terminal_channel_output = 1,
    lh_os_terminal_channel_error = 2
} lh_os_terminal_channel_t; /**< Standard input, output, or error output. */

#endif /* LH_OS_TERMINAL_CHANNEL_H */
