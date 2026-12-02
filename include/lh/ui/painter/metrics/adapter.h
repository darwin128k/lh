/**
 * @file adapter.h
 * @brief Optional glyph-metric measurement adapter for a UI painter.
 *
 * The adapter forwards drawing to a borrowed painter and supplies its optional
 * whole-text measurement operation from glyph advances when the source has no
 * whole-text measurement callback. Link this adapter only in applications
 * that need that fallback; it can pull in the UTF-8 decoder.
 */
#ifndef LH_UI_PAINTER_METRICS_ADAPTER_H
#define LH_UI_PAINTER_METRICS_ADAPTER_H

#include <lh/ui/painter.h>
#include <lh/ui/painter/metrics/adapter/fields.h>

typedef struct lh_ui_painter_metrics_adapter
{
    lh_ui_painter_metrics_adapter_fields(lh_ui_painter_t, lh_ui_painter_ops_t,
                                         lh_ui_painter_t *);
} lh_ui_painter_metrics_adapter_t;

/**
 * @brief Initialize over a distinct source painter that remains alive while the adapter is used.
 * @param self Not ::lh_null.
 * @param source Not ::lh_null and not this adapter's own painter.
 */
void lh_ui_painter_metrics_adapter_init(lh_ui_painter_metrics_adapter_t *self,
                                        lh_ui_painter_t *source);
/** @brief Get the adapted painter used by scenes and widgets. @param self Not ::lh_null. */
lh_ui_painter_t *lh_ui_painter_metrics_adapter_get_painter(
    lh_ui_painter_metrics_adapter_t *self);
/** @brief Get the current borrowed source painter. @param self Not ::lh_null. */
lh_ui_painter_t *lh_ui_painter_metrics_adapter_get_source(
    const lh_ui_painter_metrics_adapter_t *self);
/** @brief Get the forwarded operation table. @param self Not ::lh_null. */
const lh_ui_painter_ops_t *lh_ui_painter_metrics_adapter_get_ops(
    const lh_ui_painter_metrics_adapter_t *self);
/**
 * @brief Replace the borrowed source and rebuild the forwarded operation table.
 * The new source is not ::lh_null and must not be this adapter's own painter.
 * Pass the same source again after changing its mutable operation table.
 */
void lh_ui_painter_metrics_adapter_set_source(lh_ui_painter_metrics_adapter_t *self,
                                              lh_ui_painter_t *source);
/** @brief Replace the non-null operation table and rebind the adapted painter. */
void lh_ui_painter_metrics_adapter_set_ops(lh_ui_painter_metrics_adapter_t *self,
                                           const lh_ui_painter_ops_t *ops);

#endif
