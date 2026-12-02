/** @file constraints.c @brief Initialize optional UI size constraints. */

#include <lh/ui/layout/constraints.h>

#include <lh/core/math.h>
#include <lh/core/null.h>

lh_u16_t
lh_ui_layout_constraints_get_minimum_width(const lh_ui_layout_constraints_t *self)
{
    return self->minimum_width;
}

lh_u16_t
lh_ui_layout_constraints_get_minimum_height(const lh_ui_layout_constraints_t *self)
{
    return self->minimum_height;
}

lh_u16_t
lh_ui_layout_constraints_get_maximum_width(const lh_ui_layout_constraints_t *self)
{
    return self->maximum_width;
}

lh_u16_t
lh_ui_layout_constraints_get_maximum_height(const lh_ui_layout_constraints_t *self)
{
    return self->maximum_height;
}

lh_u8_t
lh_ui_layout_constraints_get_shrink(const lh_ui_layout_constraints_t *self)
{
    return self->shrink;
}

void
lh_ui_layout_constraints_set_minimum_width(lh_ui_layout_constraints_t *self, lh_u16_t minimum_width)
{
    self->minimum_width = minimum_width;
}

void
lh_ui_layout_constraints_set_minimum_height(lh_ui_layout_constraints_t *self,
                                            lh_u16_t minimum_height)
{
    self->minimum_height = minimum_height;
}

void
lh_ui_layout_constraints_set_maximum_width(lh_ui_layout_constraints_t *self, lh_u16_t maximum_width)
{
    self->maximum_width = maximum_width;
}

void
lh_ui_layout_constraints_set_maximum_height(lh_ui_layout_constraints_t *self,
                                            lh_u16_t maximum_height)
{
    self->maximum_height = maximum_height;
}

void
lh_ui_layout_constraints_set_shrink(lh_ui_layout_constraints_t *self, lh_u8_t shrink)
{
    self->shrink = shrink;
}

void
lh_ui_layout_constraints_init(lh_ui_layout_constraints_t *self, lh_u16_t minimum_width,
                              lh_u16_t minimum_height, lh_u16_t maximum_width,
                              lh_u16_t maximum_height, lh_u8_t shrink)
{
    lh_ui_layout_constraints_set_minimum_width(self, minimum_width);
    lh_ui_layout_constraints_set_minimum_height(self, minimum_height);
    lh_ui_layout_constraints_set_maximum_width(self, maximum_width < minimum_width ? minimum_width
                                                                                   : maximum_width);
    lh_ui_layout_constraints_set_maximum_height(
        self, maximum_height < minimum_height ? minimum_height : maximum_height);
    lh_ui_layout_constraints_set_shrink(self, shrink);
}

void
lh_ui_layout_constraints_get_limits(const lh_ui_layout_constraints_t *self, lh_bool_t horizontal,
                                    lh_u16_t *minimum, lh_u16_t *maximum)
{
    if (lh_null_eq(self))
    {
        *minimum = 0;
        *maximum = LH_U16_T_MAX;
        return;
    }
    *minimum = horizontal ? lh_ui_layout_constraints_get_minimum_width(self)
                          : lh_ui_layout_constraints_get_minimum_height(self);
    *maximum = horizontal ? lh_ui_layout_constraints_get_maximum_width(self)
                          : lh_ui_layout_constraints_get_maximum_height(self);
    *maximum = lh_math_max(*minimum, *maximum);
}
