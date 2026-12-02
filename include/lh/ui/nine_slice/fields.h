/** @file fields.h @brief Fields of ::lh_ui_nine_slice_t. */
#ifndef LH_UI_NINE_SLICE_FIELDS_H
#define LH_UI_NINE_SLICE_FIELDS_H

#define lh_ui_nine_slice_fields(object_type, image_type, inset_type)                               \
    object_type object;                                                                            \
    image_type images[LH_UI_NINE_SLICE_PART_COUNT];                                                \
    inset_type inset_top;                                                                          \
    inset_type inset_right;                                                                        \
    inset_type inset_bottom;                                                                       \
    inset_type inset_left
#endif
