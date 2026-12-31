/**
 * @file memory.c
 * @brief Implementation of `lh/os/clipboard/backend/memory.h`.
 */

#include <lh/os/clipboard/backend/memory.h>

#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_os_clipboard_backend_memory_has_text(lh_ptr context)
{
    const lh_str_t *storage = lh_ptr_rcast(const lh_str_t, context);

    lh_return_if(lh_null_eq(storage), lh_bool_false);
    return lh_str_is_empty(storage) ? lh_bool_false : lh_bool_true;
}

lh_bool_t
lh_os_clipboard_backend_memory_get_text(lh_ptr context, lh_str_t *out_text)
{
    const lh_str_t *storage = lh_ptr_rcast(const lh_str_t, context);

    lh_return_if(lh_null_eq(storage) || lh_null_eq(out_text) || lh_str_is_empty(storage),
                 lh_bool_false);

    lh_str_view_t view;

    lh_str_as_view(storage, lh_addr_of(view));
    lh_str_assign_view(out_text, view);
    return lh_bool_true;
}

lh_bool_t
lh_os_clipboard_backend_memory_set_text(lh_ptr context, lh_str_view_t text)
{
    lh_str_t *storage = lh_ptr_rcast(lh_str_t, context);

    lh_return_if(lh_null_eq(storage), lh_bool_false);
    lh_str_assign_view(storage, text);
    return lh_bool_true;
}

lh_void
lh_os_clipboard_backend_memory_init(lh_os_clipboard_backend_t *backend)
{
    lh_os_clipboard_backend_init(backend);
    lh_os_clipboard_backend_set_has_text(backend, lh_os_clipboard_backend_memory_has_text);
    lh_os_clipboard_backend_set_get_text(backend, lh_os_clipboard_backend_memory_get_text);
    lh_os_clipboard_backend_set_set_text(backend, lh_os_clipboard_backend_memory_set_text);
}
