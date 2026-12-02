/** @file fields.h @brief Fields of ::lh_ui_image_view_t. */
#ifndef LH_UI_IMAGE_VIEW_FIELDS_H
#define LH_UI_IMAGE_VIEW_FIELDS_H

#define lh_ui_image_view_fields(object_type, image_type, fit_type)                                 \
    object_type object;                                                                            \
    image_type image;                                                                              \
    fit_type fit
#endif
