/**
 * @file fields.h
 * @brief Storage of the independent reference set.
 */

#ifndef LH_REF_SET_FIELDS_H
#define LH_REF_SET_FIELDS_H

/**
 * @def lh_ref_set_fields(identity_type, list_type)
 * @brief Stable set identity and exact live references.
 * @param identity_type Pointer to the set itself.
 * @param list_type Intrusive list type.
 */
#define lh_ref_set_fields(identity_type, list_type)                                                \
    identity_type identity;                                                                        \
    list_type list

#endif /* LH_REF_SET_FIELDS_H */
