/**
 * @file frame.h
 * @brief Active call frame (::lh_web_js_vm_frame_t) on the JS VM call stack.
 */

#ifndef LH_WEB_JS_VM_FRAME_H
#define LH_WEB_JS_VM_FRAME_H

#include <lh/core/web/js/value.h>
#include <lh/core/web/js/vm/frame/fields.h>

/**
 * @struct lh_web_js_vm_frame
 * @brief Saved return address and local variable slice for one function call.
 */
struct lh_web_js_vm_frame
{
    /** Members: ::lh_web_js_vm_frame_fields. */
    lh_web_js_vm_frame_fields(lh_u32_t, lh_usize_t, lh_web_js_value_t);
};

/** @copybrief lh_web_js_vm_frame */
typedef struct lh_web_js_vm_frame lh_web_js_vm_frame_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Return bytecode offset (level 1). */
lh_u32_t
lh_web_js_vm_frame_get_return_pc(const lh_web_js_vm_frame_t *self);

/** @brief Store return bytecode offset (level 1). */
lh_void
lh_web_js_vm_frame_set_return_pc(lh_web_js_vm_frame_t *self, lh_u32_t return_pc);

/** @brief Base index in VM locals stack (level 1). */
lh_usize_t
lh_web_js_vm_frame_get_local_base(const lh_web_js_vm_frame_t *self);

/** @brief Store base index in VM locals stack (level 1). */
lh_void
lh_web_js_vm_frame_set_local_base(lh_web_js_vm_frame_t *self, lh_usize_t local_base);

/** @brief Number of local slots owned by this frame (level 1). */
lh_usize_t
lh_web_js_vm_frame_get_local_count(const lh_web_js_vm_frame_t *self);

/** @brief Store number of local slots owned by this frame (level 1). */
lh_void
lh_web_js_vm_frame_set_local_count(lh_web_js_vm_frame_t *self, lh_usize_t local_count);

/** @brief Active closure index in VM closures table (level 1). */
lh_usize_t
lh_web_js_vm_frame_get_closure_idx(const lh_web_js_vm_frame_t *self);

/** @brief Store active closure index in VM closures table (level 1). */
lh_void
lh_web_js_vm_frame_set_closure_idx(lh_web_js_vm_frame_t *self, lh_usize_t closure_idx);

/** @brief Borrow the `this` binding for this call frame (level 1). */
const lh_web_js_value_t *
lh_web_js_vm_frame_get_this(const lh_web_js_vm_frame_t *self);

/** @brief Access the mutable `this` binding for this call frame (level 1). */
lh_web_js_value_t *
lh_web_js_vm_frame_get_this_mut(lh_web_js_vm_frame_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_VM_FRAME_H */
