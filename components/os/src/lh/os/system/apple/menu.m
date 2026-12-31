/**
 * @file menu.m
 * @brief AppKit backend for `lh/os/system/menu.h`.
 */

#import <AppKit/AppKit.h>

#include <lh/os/system/menu.h>

#include <lh/core/cast/static.h>
#include <lh/core/util/addr.h>
#include <lh/core/util/return.h>

@interface LHMenuTarget : NSObject
@property (nonatomic, assign) lh_u32_t chosenId;
- (void)onMenuItem:(id)sender;
@end

@implementation LHMenuTarget

- (void)onMenuItem:(id)sender
{
    if ([sender isKindOfClass:[NSMenuItem class]])
    {
        self.chosenId = lh_cast_static(lh_u32_t, [(NSMenuItem *)sender tag]);
    }
}

@end

lh_u32_t
lh_os_system_menu_popup(lh_os_system_window_handle_t owner, const lh_os_menu_item_t *items,
                        lh_usize_t count, int x, int y)
{
    lh_return_if(lh_null_eq(items) || count == 0U, 0U);

    @autoreleasepool
    {
        NSWindow *window = lh_null_ne(owner) ? (__bridge NSWindow *)owner : [NSApp keyWindow];
        NSView *view = window != nil ? [window contentView] : nil;

        lh_return_if(view == nil, 0U);

        NSMenu *menu = [[NSMenu alloc] initWithTitle:@""];
        LHMenuTarget *target = [[LHMenuTarget alloc] init];

        lh_return_if(menu == nil || target == nil, 0U);
        [menu setAutoenablesItems:NO];
        target.chosenId = 0U;

        for (lh_usize_t i = 0U; i < count; ++i)
        {
            const lh_os_menu_item_kind_t kind = lh_os_menu_item_get_kind(lh_addr_of(items[i]));

            if (kind == lh_os_menu_item_kind_separator)
            {
                [menu addItem:[NSMenuItem separatorItem]];
                continue;
            }

            const lh_str_view_t label = lh_os_menu_item_get_label(lh_addr_of(items[i]));
            const lh_usize_t label_size = lh_str_view_get_size(lh_addr_of(label));
            const lh_str_cptr label_data = lh_str_view_get_data(lh_addr_of(label));
            NSString *ns_label =
                (label_size > 0U && lh_null_ne(label_data))
                    ? [[NSString alloc] initWithBytes:label_data
                                               length:lh_cast_static(NSUInteger, label_size)
                                             encoding:NSUTF8StringEncoding]
                    : @"";
            NSMenuItem *mi =
                [[NSMenuItem alloc] initWithTitle:(ns_label != nil ? ns_label : @"")
                                           action:@selector(onMenuItem:)
                                    keyEquivalent:@""];

            if (mi != nil)
            {
                [mi setTarget:target];
                [mi setTag:lh_cast_static(NSInteger, lh_os_menu_item_get_id(lh_addr_of(items[i])))];
                [mi setEnabled:lh_os_menu_item_is_enabled(lh_addr_of(items[i])) ? YES : NO];
                if (kind == lh_os_menu_item_kind_check)
                {
                    [mi setState:lh_os_menu_item_is_checked(lh_addr_of(items[i]))
                                     ? NSControlStateValueOn
                                     : NSControlStateValueOff];
                }
                [menu addItem:mi];
            }
        }

        [menu popUpMenuPositioningItem:nil atLocation:NSMakePoint(x, y) inView:view];
        return target.chosenId;
    }
}
