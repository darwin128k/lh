/** @file rule.c @brief Accessors and setup for one theme selector. */
#include <lh/ui/theme/rule.h>

lh_ui_theme_match_cb
lh_ui_theme_rule_get_match(const lh_ui_theme_rule_t *self)
{
    return self->match;
}

void
lh_ui_theme_rule_set_match(lh_ui_theme_rule_t *self, lh_ui_theme_match_cb match)
{
    self->match = match;
}

const void *
lh_ui_theme_rule_get_context(const lh_ui_theme_rule_t *self)
{
    return self->context;
}

void
lh_ui_theme_rule_set_context(lh_ui_theme_rule_t *self, const void *context)
{
    self->context = context;
}

const lh_ui_style_t *
lh_ui_theme_rule_get_style(const lh_ui_theme_rule_t *self)
{
    return self->style;
}

void
lh_ui_theme_rule_set_style(lh_ui_theme_rule_t *self, const lh_ui_style_t *style)
{
    self->style = style;
}

void
lh_ui_theme_rule_init(lh_ui_theme_rule_t *self, lh_ui_theme_match_cb match, const void *context,
                      const lh_ui_style_t *style)
{
    lh_ui_theme_rule_set_match(self, match);
    lh_ui_theme_rule_set_context(self, context);
    lh_ui_theme_rule_set_style(self, style);
}
