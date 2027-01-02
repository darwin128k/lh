/**
 * @file fields.h
 * @brief Fields of the abstract loading backend.
 */

#ifndef LH_LOADER_BACKEND_FIELDS_H
#define LH_LOADER_BACKEND_FIELDS_H

/**
 * @def lh_loader_backend_fields(state_type, prepare_type, action_type)
 * @brief The five function slots of an abstract loading backend.
 * @param state_type State observation callback type.
 * @param prepare_type Acquisition callback type.
 * @param action_type Activation, deactivation and release callback type.
 */
#define lh_loader_backend_fields(state_type, prepare_type, action_type)                            \
    state_type state;                                                                              \
    prepare_type prepare;                                                                          \
    action_type activate;                                                                          \
    action_type deactivate;                                                                        \
    action_type release

#endif /* LH_LOADER_BACKEND_FIELDS_H */
