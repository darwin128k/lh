/** @file rule.h @brief One caller-owned object selector and its shared style.
 */

#ifndef LH_UI_THEME_RULE_H
#define LH_UI_THEME_RULE_H

#include <lh/ui/theme/match/cb.h>
#include <lh/ui/theme/rule/fields.h>

typedef struct lh_ui_theme_rule
{
    lh_ui_theme_rule_fields(lh_ui_theme_match_cb, const void *, const lh_ui_style_t *);
} lh_ui_theme_rule_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_theme_match_cb
lh_ui_theme_rule_get_match(const lh_ui_theme_rule_t *self);

/** @brief Replace this rule's matcher. */
void
lh_ui_theme_rule_set_match(lh_ui_theme_rule_t *self, lh_ui_theme_match_cb match);

const void *
lh_ui_theme_rule_get_context(const lh_ui_theme_rule_t *self);

/** @brief Replace the borrowed matcher context. */
void
lh_ui_theme_rule_set_context(lh_ui_theme_rule_t *self, const void *context);

const lh_ui_style_t *
lh_ui_theme_rule_get_style(const lh_ui_theme_rule_t *self);

/** @brief Replace the borrowed style selected by this rule. */
void
lh_ui_theme_rule_set_style(lh_ui_theme_rule_t *self, const lh_ui_style_t *style);

/** @brief Initialize one rule; the style and match context remain caller-owned.
 */
void
lh_ui_theme_rule_init(lh_ui_theme_rule_t *self, lh_ui_theme_match_cb match, const void *context,
                      const lh_ui_style_t *style);

LH_COMPILER_EXTERN_C_END

#endif
