/** @file constraints.c @brief Initialize optional UI size constraints. */

#include <lh/ui/layout/constraints.h>

lh_u16_t lh_ui_layout_constraints_get_minimum_width(const lh_ui_layout_constraints_t *self)
{
    return self->minimum_width;
}

lh_u16_t lh_ui_layout_constraints_get_minimum_height(const lh_ui_layout_constraints_t *self)
{
    return self->minimum_height;
}

lh_u16_t lh_ui_layout_constraints_get_maximum_width(const lh_ui_layout_constraints_t *self)
{
    return self->maximum_width;
}

lh_u16_t lh_ui_layout_constraints_get_maximum_height(const lh_ui_layout_constraints_t *self)
{
    return self->maximum_height;
}

lh_u8_t lh_ui_layout_constraints_get_shrink(const lh_ui_layout_constraints_t *self)
{
    return self->shrink;
}

void
lh_ui_layout_constraints_init(lh_ui_layout_constraints_t *self,
                              lh_u16_t minimum_width, lh_u16_t minimum_height,
                              lh_u16_t maximum_width, lh_u16_t maximum_height,
                              lh_u8_t shrink)
{
    self->minimum_width = minimum_width;
    self->minimum_height = minimum_height;
    self->maximum_width = maximum_width < minimum_width ? minimum_width : maximum_width;
    self->maximum_height = maximum_height < minimum_height ? minimum_height : maximum_height;
    self->shrink = shrink;
}
