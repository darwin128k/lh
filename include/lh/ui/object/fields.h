/** @file fields.h @brief Fields common to every UI object. */
#ifndef LH_UI_OBJECT_FIELDS_H
#define LH_UI_OBJECT_FIELDS_H

#define lh_ui_object_fields(rect_type, object_ptr_type, class_ptr_type, style_ptr_type,            \
                            constraints_ptr_type, flags_type, extent_type, baseline_type,          \
                            damage_ptr_type, revision_type, offset_type, outset_type, state_type)  \
    rect_type bounds;                                                                              \
    object_ptr_type parent;                                                                        \
    object_ptr_type first_child;                                                                   \
    object_ptr_type next_sibling;                                                                  \
    class_ptr_type object_class;                                                                   \
    style_ptr_type style;                                                                          \
    constraints_ptr_type layout_constraints;                                                       \
    flags_type flags;                                                                              \
    state_type state;                                                                              \
    extent_type preferred_width;                                                                   \
    extent_type preferred_height;                                                                  \
    baseline_type baseline;                                                                        \
    lh_u8_t layout_grow;                                                                           \
    damage_ptr_type damage;                                                                        \
    revision_type style_revision;                                                                  \
    offset_type children_offset;                                                                   \
    outset_type paint_outset_top;                                                                  \
    outset_type paint_outset_right;                                                                \
    outset_type paint_outset_bottom;                                                               \
    outset_type paint_outset_left
#endif
