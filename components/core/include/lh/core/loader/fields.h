/**
 * @file fields.h
 * @brief Fields of a synchronous abstract loader.
 */

#ifndef LH_LOADER_FIELDS_H
#define LH_LOADER_FIELDS_H

/**
 * @def lh_loader_fields(identity_type, backend_type, context_type, flag_type)
 * @brief Stable identity, borrowed operations and reentry guard.
 * @param identity_type Pointer to the loader itself.
 * @param backend_type Pointer to immutable backend slots.
 * @param context_type Backend-owned object pointer.
 * @param flag_type Reentry flag type.
 */
#define lh_loader_fields(identity_type, backend_type, context_type, flag_type)                     \
    identity_type identity;                                                                        \
    backend_type backend;                                                                          \
    context_type context;                                                                          \
    flag_type busy

#endif /* LH_LOADER_FIELDS_H */
