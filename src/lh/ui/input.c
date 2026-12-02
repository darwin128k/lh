/** @file input.c @brief Device-independent UI action state. */
#include <lh/ui/input.h>

lh_u8_t
lh_ui_input_get_pressed(const lh_ui_input_t *self)
{
    return self->pressed;
}

lh_u8_t
lh_ui_input_get_held(const lh_ui_input_t *self)
{
    return self->held;
}

lh_u32_t
lh_ui_input_get_text_codepoint(const lh_ui_input_t *self)
{
    return self->text_codepoint;
}

void
lh_ui_input_set_pressed(lh_ui_input_t *self, lh_u8_t actions)
{
    self->pressed = actions;
}

void
lh_ui_input_set_held(lh_ui_input_t *self, lh_u8_t actions)
{
    self->held = actions;
}

lh_u8_t
lh_ui_input_get_text_action(const lh_ui_input_t *self)
{
    return self->text_action;
}

void
lh_ui_input_set_text_codepoint(lh_ui_input_t *self, lh_u32_t text_codepoint)
{
    self->text_codepoint = text_codepoint;
}

void
lh_ui_input_set_text_action(lh_ui_input_t *self, lh_u8_t text_action)
{
    self->text_action = text_action;
}

void
lh_ui_input_set_text_codepoint_v(lh_ui_input_t *self, lh_u32_t codepoint)
{
    if (codepoint == 0 || codepoint > 0x10FFFFu || (codepoint >= 0xD800u && codepoint <= 0xDFFFu))
    {
        codepoint = 0;
    }
    lh_ui_input_set_text_codepoint(self, codepoint);
}

void
lh_ui_input_set_text_action_v(lh_ui_input_t *self, lh_u8_t action)
{
    if (action > LH_UI_TEXT_ACTION_END)
    {
        action = LH_UI_TEXT_ACTION_NONE;
    }
    lh_ui_input_set_text_action(self, action);
}

void
lh_ui_input_init(lh_ui_input_t *self)
{
    lh_ui_input_set_pressed(self, 0);
    lh_ui_input_set_held(self, 0);
    lh_ui_input_set_text_codepoint(self, 0);
    lh_ui_input_set_text_action(self, LH_UI_TEXT_ACTION_NONE);
}

lh_bool_t
lh_ui_input_is_pressed(const lh_ui_input_t *self, lh_u8_t actions)
{
    return (lh_bool_t)((lh_ui_input_get_pressed(self) & actions) != 0);
}
