/**
 * @file fields.h
 * @brief Storage of a caller-owned reference token.
 */

#ifndef LH_REF_SET_REF_FIELDS_H
#define LH_REF_SET_REF_FIELDS_H

/**
 * @def lh_ref_set_ref_fields(owner_type, key_type, node_type)
 * @brief Owner, borrowed object identity and intrusive link.
 * @param owner_type Pointer to the reference set.
 * @param key_type Pointer to the referenced object.
 * @param node_type Intrusive list node type.
 */
#define lh_ref_set_ref_fields(owner_type, key_type, node_type)                                     \
    owner_type owner;                                                                              \
    key_type key;                                                                                  \
    node_type node

#endif /* LH_REF_SET_REF_FIELDS_H */
