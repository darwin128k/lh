/** @file theme.h @brief Caller-owned ordered object style rules for a scene. */
#ifndef LH_UI_THEME_H
#define LH_UI_THEME_H

#include <lh/ui/theme/fields.h>
#include <lh/ui/theme/rule.h>

/** @brief Allocation-free theme; borrowed rules and styles outlive each use.
 * Rules are evaluated in array order, and the first matching rule wins.
 */
typedef struct lh_ui_theme
{
    lh_ui_theme_fields(const lh_ui_theme_rule_t *, lh_u8_t, const lh_ui_style_t *);
} lh_ui_theme_t;

LH_COMPILER_EXTERN_C_BEGIN

const lh_ui_theme_rule_t *
lh_ui_theme_get_rules(const lh_ui_theme_t *self);

/** @brief Replace rule storage without changing the configured count. */
void
lh_ui_theme_set_rules(lh_ui_theme_t *self, const lh_ui_theme_rule_t *rules);

lh_u8_t
lh_ui_theme_get_count(const lh_ui_theme_t *self);

/** @brief Replace the configured rule count without validating its storage. */
void
lh_ui_theme_set_count(lh_ui_theme_t *self, lh_u8_t count);

const lh_ui_style_t *
lh_ui_theme_get_fallback(const lh_ui_theme_t *self);

/** @brief Replace the borrowed fallback style. */
void
lh_ui_theme_set_fallback(lh_ui_theme_t *self, const lh_ui_style_t *fallback);

/** @brief Bind borrowed rules and fallback; null rules mean no match rules.
 * Re-run scene style synchronization after changing the rules or their styles.
 */
void
lh_ui_theme_init(lh_ui_theme_t *self, const lh_ui_theme_rule_t *rules, lh_u8_t count,
                 const lh_ui_style_t *fallback);

/** @brief Resolve a style by the first matching rule, or the fallback. */
const lh_ui_style_t *
lh_ui_theme_get_style(const lh_ui_theme_t *self, const lh_ui_object_t *object);

LH_COMPILER_EXTERN_C_END

#endif
