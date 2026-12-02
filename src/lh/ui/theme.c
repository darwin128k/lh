/** @file theme.c @brief Ordered allocation-free style rule resolution. */
#include <lh/ui/theme.h>

const lh_ui_theme_rule_t *
lh_ui_theme_get_rules(const lh_ui_theme_t *self)
{
    return self->rules;
}

void
lh_ui_theme_set_rules(lh_ui_theme_t *self, const lh_ui_theme_rule_t *rules)
{
    self->rules = rules;
}

lh_u8_t
lh_ui_theme_get_count(const lh_ui_theme_t *self)
{
    return self->count;
}

void
lh_ui_theme_set_count(lh_ui_theme_t *self, lh_u8_t count)
{
    self->count = count;
}

const lh_ui_style_t *
lh_ui_theme_get_fallback(const lh_ui_theme_t *self)
{
    return self->fallback;
}

void
lh_ui_theme_set_fallback(lh_ui_theme_t *self, const lh_ui_style_t *fallback)
{
    self->fallback = fallback;
}

void
lh_ui_theme_init(lh_ui_theme_t *self, const lh_ui_theme_rule_t *rules, lh_u8_t count,
                 const lh_ui_style_t *fallback)
{
    lh_ui_theme_set_rules(self, rules);
    lh_ui_theme_set_count(self, rules == lh_null ? 0 : count);
    lh_ui_theme_set_fallback(self, fallback);
}

const lh_ui_style_t *
lh_ui_theme_get_style(const lh_ui_theme_t *self, const lh_ui_object_t *object)
{
    const lh_ui_theme_rule_t *rules = lh_ui_theme_get_rules(self);
    lh_u8_t count = lh_ui_theme_get_count(self);

    for (lh_u8_t i = 0; i < count; ++i)
    {
        lh_ui_theme_match_cb match = lh_ui_theme_rule_get_match(&rules[i]);
        if (match != lh_null && match(object, lh_ui_theme_rule_get_context(&rules[i])))
        {
            return lh_ui_theme_rule_get_style(&rules[i]);
        }
    }
    return lh_ui_theme_get_fallback(self);
}
