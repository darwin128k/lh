/**
 * @file clipboard.m
 * @brief AppKit backend for `lh/os/system/clipboard.h`.
 *
 * Uses `NSPasteboard` (`generalPasteboard`, `NSPasteboardTypeString`), which
 * is available since macOS 10.6 including High Sierra (10.13).
 */

#import <AppKit/AppKit.h>

#include <lh/os/system/clipboard.h>

#include <lh/core/cast/static.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_os_system_clipboard_has_text(void)
{
    @autoreleasepool
    {
        NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];
        lh_return_if(pasteboard == nil, lh_bool_false);
        return [pasteboard stringForType:NSPasteboardTypeString] != nil ? lh_bool_true
                                                                        : lh_bool_false;
    }
}

lh_bool_t
lh_os_system_clipboard_try_get_text(lh_str_t *out_text)
{
    lh_return_if(lh_null_eq(out_text), lh_bool_false);
    @autoreleasepool
    {
        NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];
        lh_return_if(pasteboard == nil, lh_bool_false);

        NSString *text = [pasteboard stringForType:NSPasteboardTypeString];
        lh_return_if(text == nil, lh_bool_false);

        const char *utf8 = [text UTF8String];
        lh_return_if(utf8 == NULL, lh_bool_false);

        NSUInteger bytes = [text lengthOfBytesUsingEncoding:NSUTF8StringEncoding];

        lh_str_clear(out_text);
        lh_str_append(out_text, utf8, lh_cast_static(lh_usize_t, bytes));
        return lh_bool_true;
    }
}

lh_bool_t
lh_os_system_clipboard_try_set_text(lh_str_view_t text)
{
    @autoreleasepool
    {
        NSPasteboard *pasteboard = [NSPasteboard generalPasteboard];
        lh_return_if(pasteboard == nil, lh_bool_false);
        [pasteboard clearContents];

        const lh_str_cptr data = lh_str_view_get_data(lh_addr_of(text));
        const lh_usize_t size = lh_str_view_get_size(lh_addr_of(text));

        if (size == 0U || lh_null_eq(data))
        {
            return [pasteboard setString:@"" forType:NSPasteboardTypeString] ? lh_bool_true
                                                                             : lh_bool_false;
        }

        NSString *ns_text = [[NSString alloc] initWithBytes:data
                                                     length:lh_cast_static(NSUInteger, size)
                                                   encoding:NSUTF8StringEncoding];

        lh_return_if(ns_text == nil, lh_bool_false);
        return [pasteboard setString:ns_text forType:NSPasteboardTypeString] ? lh_bool_true
                                                                              : lh_bool_false;
    }
}
