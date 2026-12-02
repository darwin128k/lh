/** @file layout.c @brief Parent-first layout pass for a UI scene. */

#include <lh/ui/code.h>

#include <lh/ui/scene.h>

#if defined(LH_UI_CODE_BANKED)
static lh_ui_scene_t *lh_ui_scene_layout_target;
LH_UI_CODE_BANK_1_NOINLINE
static void
lh_ui_scene_layout_banked(void);
#endif

#if defined(LH_UI_CODE_BANKED)
LH_UI_CODE_BANK_1_NOINLINE
static void
lh_ui_scene_layout_impl(lh_ui_scene_t *self)
#else
void
lh_ui_scene_layout(lh_ui_scene_t *self)
#endif
{
    const lh_ui_object_t *root = self->root;
    const lh_ui_object_t *object = root;
    const lh_ui_object_t *next;
    const lh_ui_object_class_t *class;
    lh_ui_object_layout_cb layout;

    if (!lh_ui_object_is_layout_dirty(root))
    {
        return;
    }

    /* Each node is cleared immediately before its callback. A callback that
       changes layout inputs therefore leaves its ancestors dirty for another
       pass. */
    while (object != lh_null)
    {
        lh_ui_object_clear_layout_dirty((lh_ui_object_t *)object);
        if (lh_ui_object_is_collapsed(object))
        {
            object = lh_ui_scene_next_after_subtree(root, object);
            continue;
        }
        class = lh_ui_object_get_class(object);
        if (class != lh_null)
        {
            layout = lh_ui_object_class_get_layout(class);
            if (layout != lh_null)
            {
                layout((lh_ui_object_t *)object);
            }
        }

        next = lh_ui_object_get_first_child(object);
        if (next == lh_null)
        {
            while (object != root && (next = lh_ui_object_get_next_sibling(object)) == lh_null)
            {
                object = lh_ui_object_get_parent(object);
            }
            if (object == root && next == lh_null)
            {
                break;
            }
            object = next;
        }
        else
        {
            object = next;
        }
    }
}

#if defined(LH_UI_CODE_BANKED)
static void
lh_ui_scene_layout_banked(void)
{
    lh_ui_scene_layout_impl(lh_ui_scene_layout_target);
}

void
lh_ui_scene_layout(lh_ui_scene_t *self)
{
    lh_ui_scene_layout_target = self;
    LH_UI_CALL_CODE_BANK(1, lh_ui_scene_layout_banked);
}
#endif
