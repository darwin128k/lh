/**
 * @file dialog.m
 * @brief AppKit backend for `lh/os/system/dialog.h`.
 *
 * Uses `NSOpenPanel` and `NSSavePanel` (`setAllowedFileTypes:`, `runModal`),
 * compatible with macOS High Sierra (10.13).
 */

#import <AppKit/AppKit.h>

#include <lh/os/system/dialog.h>

#include <lh/core/attribute/unused.h>
#include <lh/core/cast/static.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_os_system_dialog_try_open_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t filter_label, lh_str_view_t extensions,
                                  lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(owner);
    LH_ATTRIBUTE_UNUSED(filter_label);
    lh_return_if(lh_null_eq(out_path), lh_bool_false);

    @autoreleasepool
    {
        NSOpenPanel *panel = [NSOpenPanel openPanel];

        lh_return_if(panel == nil, lh_bool_false);
        [panel setCanChooseFiles:YES];
        [panel setCanChooseDirectories:NO];
        [panel setAllowsMultipleSelection:NO];

        const lh_usize_t title_size = lh_str_view_get_size(lh_addr_of(title));
        const lh_str_cptr title_data = lh_str_view_get_data(lh_addr_of(title));

        if (title_size > 0U && lh_null_ne(title_data))
        {
            NSString *ns_title = [[NSString alloc] initWithBytes:title_data
                                                          length:lh_cast_static(NSUInteger, title_size)
                                                        encoding:NSUTF8StringEncoding];

            if (ns_title != nil)
            {
                [panel setTitle:ns_title];
            }
        }

        const lh_usize_t ext_size = lh_str_view_get_size(lh_addr_of(extensions));
        const lh_str_cptr ext_data = lh_str_view_get_data(lh_addr_of(extensions));

        if (ext_size > 0U && lh_null_ne(ext_data))
        {
            NSString *ns_ext = [[NSString alloc] initWithBytes:ext_data
                                                        length:lh_cast_static(NSUInteger, ext_size)
                                                      encoding:NSUTF8StringEncoding];

            if (ns_ext != nil)
            {
                NSArray<NSString *> *types = [ns_ext componentsSeparatedByString:@";"];

                [panel setAllowedFileTypes:types];
            }
        }

        if ([panel runModal] != NSModalResponseOK)
        {
            return lh_bool_false;
        }

        NSURL *url = [[panel URLs] firstObject];

        lh_return_if(url == nil, lh_bool_false);

        NSString *path = [url path];

        lh_return_if(path == nil, lh_bool_false);

        const char *utf8 = [path UTF8String];

        lh_return_if(utf8 == NULL, lh_bool_false);
        lh_str_clear(out_path);
        lh_str_append(out_path, utf8,
                      lh_cast_static(lh_usize_t, [path lengthOfBytesUsingEncoding:NSUTF8StringEncoding]));
        return lh_bool_true;
    }
}

lh_bool_t
lh_os_system_dialog_try_save_file(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                  lh_str_view_t default_name, lh_str_view_t filter_label,
                                  lh_str_view_t extensions, lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(owner);
    LH_ATTRIBUTE_UNUSED(filter_label);
    lh_return_if(lh_null_eq(out_path), lh_bool_false);

    @autoreleasepool
    {
        NSSavePanel *panel = [NSSavePanel savePanel];

        lh_return_if(panel == nil, lh_bool_false);

        const lh_usize_t title_size = lh_str_view_get_size(lh_addr_of(title));
        const lh_str_cptr title_data = lh_str_view_get_data(lh_addr_of(title));

        if (title_size > 0U && lh_null_ne(title_data))
        {
            NSString *ns_title = [[NSString alloc] initWithBytes:title_data
                                                          length:lh_cast_static(NSUInteger, title_size)
                                                        encoding:NSUTF8StringEncoding];

            if (ns_title != nil)
            {
                [panel setTitle:ns_title];
            }
        }

        const lh_usize_t name_size = lh_str_view_get_size(lh_addr_of(default_name));
        const lh_str_cptr name_data = lh_str_view_get_data(lh_addr_of(default_name));

        if (name_size > 0U && lh_null_ne(name_data))
        {
            NSString *ns_name = [[NSString alloc] initWithBytes:name_data
                                                         length:lh_cast_static(NSUInteger, name_size)
                                                       encoding:NSUTF8StringEncoding];

            if (ns_name != nil)
            {
                [panel setNameFieldStringValue:ns_name];
            }
        }

        const lh_usize_t ext_size = lh_str_view_get_size(lh_addr_of(extensions));
        const lh_str_cptr ext_data = lh_str_view_get_data(lh_addr_of(extensions));

        if (ext_size > 0U && lh_null_ne(ext_data))
        {
            NSString *ns_ext = [[NSString alloc] initWithBytes:ext_data
                                                        length:lh_cast_static(NSUInteger, ext_size)
                                                      encoding:NSUTF8StringEncoding];

            if (ns_ext != nil)
            {
                NSArray<NSString *> *types = [ns_ext componentsSeparatedByString:@";"];

                [panel setAllowedFileTypes:types];
            }
        }

        if ([panel runModal] != NSModalResponseOK)
        {
            return lh_bool_false;
        }

        NSURL *url = [panel URL];

        lh_return_if(url == nil, lh_bool_false);

        NSString *path = [url path];

        lh_return_if(path == nil, lh_bool_false);

        const char *utf8 = [path UTF8String];

        lh_return_if(utf8 == NULL, lh_bool_false);
        lh_str_clear(out_path);
        lh_str_append(out_path, utf8,
                      lh_cast_static(lh_usize_t, [path lengthOfBytesUsingEncoding:NSUTF8StringEncoding]));
        return lh_bool_true;
    }
}

lh_bool_t
lh_os_system_dialog_try_open_folder(lh_os_system_window_handle_t owner, lh_str_view_t title,
                                    lh_str_t *out_path)
{
    LH_ATTRIBUTE_UNUSED(owner);
    lh_return_if(lh_null_eq(out_path), lh_bool_false);

    @autoreleasepool
    {
        NSOpenPanel *panel = [NSOpenPanel openPanel];

        lh_return_if(panel == nil, lh_bool_false);
        [panel setCanChooseFiles:NO];
        [panel setCanChooseDirectories:YES];
        [panel setAllowsMultipleSelection:NO];

        const lh_usize_t title_size = lh_str_view_get_size(lh_addr_of(title));
        const lh_str_cptr title_data = lh_str_view_get_data(lh_addr_of(title));

        if (title_size > 0U && lh_null_ne(title_data))
        {
            NSString *ns_title = [[NSString alloc] initWithBytes:title_data
                                                          length:lh_cast_static(NSUInteger, title_size)
                                                        encoding:NSUTF8StringEncoding];

            if (ns_title != nil)
            {
                [panel setTitle:ns_title];
            }
        }

        if ([panel runModal] != NSModalResponseOK)
        {
            return lh_bool_false;
        }

        NSURL *url = [[panel URLs] firstObject];

        lh_return_if(url == nil, lh_bool_false);

        NSString *path = [url path];

        lh_return_if(path == nil, lh_bool_false);

        const char *utf8 = [path UTF8String];

        lh_return_if(utf8 == NULL, lh_bool_false);
        lh_str_clear(out_path);
        lh_str_append(out_path, utf8,
                      lh_cast_static(lh_usize_t, [path lengthOfBytesUsingEncoding:NSUTF8StringEncoding]));
        return lh_bool_true;
    }
}

lh_os_dialog_choice_t
lh_os_system_dialog_message(lh_os_system_window_handle_t owner, lh_str_view_t title,
                            lh_str_view_t text, lh_os_dialog_buttons_t buttons)
{
    LH_ATTRIBUTE_UNUSED(owner);
    @autoreleasepool
    {
        NSAlert *alert = [[NSAlert alloc] init];

        lh_return_if(alert == nil, lh_os_dialog_choice_none);

        const lh_usize_t title_size = lh_str_view_get_size(lh_addr_of(title));
        const lh_str_cptr title_data = lh_str_view_get_data(lh_addr_of(title));
        NSString *ns_title = (title_size > 0U && lh_null_ne(title_data))
                                 ? [[NSString alloc] initWithBytes:title_data
                                                            length:lh_cast_static(NSUInteger, title_size)
                                                          encoding:NSUTF8StringEncoding]
                                 : @"";
        const lh_usize_t text_size = lh_str_view_get_size(lh_addr_of(text));
        const lh_str_cptr text_data = lh_str_view_get_data(lh_addr_of(text));
        NSString *ns_text = (text_size > 0U && lh_null_ne(text_data))
                                ? [[NSString alloc] initWithBytes:text_data
                                                           length:lh_cast_static(NSUInteger, text_size)
                                                         encoding:NSUTF8StringEncoding]
                                : @"";

        [alert setMessageText:ns_title != nil ? ns_title : @""];
        [alert setInformativeText:ns_text != nil ? ns_text : @""];

        switch (buttons)
        {
        case lh_os_dialog_buttons_ok_cancel:
            [alert addButtonWithTitle:@"OK"];
            [alert addButtonWithTitle:@"Cancel"];
            break;
        case lh_os_dialog_buttons_yes_no:
            [alert addButtonWithTitle:@"Yes"];
            [alert addButtonWithTitle:@"No"];
            break;
        case lh_os_dialog_buttons_yes_no_cancel:
            [alert addButtonWithTitle:@"Yes"];
            [alert addButtonWithTitle:@"No"];
            [alert addButtonWithTitle:@"Cancel"];
            break;
        case lh_os_dialog_buttons_ok:
        default:
            [alert addButtonWithTitle:@"OK"];
            break;
        }

        const NSModalResponse resp = [alert runModal];

        switch (buttons)
        {
        case lh_os_dialog_buttons_ok_cancel:
            return resp == NSAlertFirstButtonReturn ? lh_os_dialog_choice_ok
                                                    : lh_os_dialog_choice_cancel;
        case lh_os_dialog_buttons_yes_no:
            return resp == NSAlertFirstButtonReturn ? lh_os_dialog_choice_yes
                                                    : lh_os_dialog_choice_no;
        case lh_os_dialog_buttons_yes_no_cancel:
            if (resp == NSAlertFirstButtonReturn)
            {
                return lh_os_dialog_choice_yes;
            }
            if (resp == NSAlertSecondButtonReturn)
            {
                return lh_os_dialog_choice_no;
            }
            return lh_os_dialog_choice_cancel;
        case lh_os_dialog_buttons_ok:
        default:
            return lh_os_dialog_choice_ok;
        }
    }
}
