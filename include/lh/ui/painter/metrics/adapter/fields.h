/** @file fields.h @brief Fields of the optional painter metrics adapter. */
#ifndef LH_UI_PAINTER_METRICS_ADAPTER_FIELDS_H
#define LH_UI_PAINTER_METRICS_ADAPTER_FIELDS_H

#define lh_ui_painter_metrics_adapter_fields(painter_type, ops_type, source_type)                  \
    painter_type painter;                                                                          \
    ops_type ops;                                                                                  \
    source_type source

#endif
