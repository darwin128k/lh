# lh/ui — the map

One page: what lh/ui is made of, how a frame goes through it, the rules it keeps,
and what is not there yet. Written 2026-12-03, after the box, the layouts as
boxes, the window taken apart into bricks and the move to the core's rectangle.

## What it is

A retained user interface: a tree of objects the application owns, a scene that
routes input and focus through the tree and repaints only what changed, and a
painter that draws. It needs no operating system and allocates nothing. Every
part is a brick with one job; a widget, a window, a dialog are compositions of
bricks, never a monolith that redoes them.

## The layers, bottom up

| Layer | What it is | Where |
|---|---|---|
| Core data | the rectangle (`lh_math_rect_t` = origin + size, `int`), pixels (`lh_pixel_buffer_t`), pixel kernels (`lh/core/pixel/span.h`), fonts | `lh/core/math`, `lh/core/pixel`, `lh/core/font` |
| Painter contract | what drawing needs: clip, fill a rectangle, text, image, opacity, metrics; a backend fills the table | `painter.h`, `painter/ops.h` |
| Software painter | the painter over `0xAARRGGBB` pixels | `painter/soft.h` |
| Object, style, class | an object: its place in the tree, bounds, flags; a style: colours per state, border, padding, shadow, font, inherited from parents; a class: the slots (paint, layout, pointer, activate, ...) | `object.h`, `style.h`, `object/class.h` |
| Box | shadow, background and border of any object from its style, and the content inside border and padding, as in CSS | `box.h` |
| Layouts | containers that paint their box and place their children inside it | `linear/layout.h`, `grid/layout.h`, `scroll/view.h` |
| Parts | behaviours that work on another object | `drag/handle.h` (moves), `resize/grip.h` (resizes) |
| Widgets | the box plus their own content | `label`, `button`, `checkbox`, `slider` (track and thumb are parts with styles of their own), `progress`, `panel`, `text/field`, `text/block`, `keyboard` (its keys are a part with a style of its own), `list`, `image_view`, `nine_slice`, `canvas` |
| Compositions | what is built of the above | `dialog.h` (modal overlay that centres its content), `window/stack.h` (overlapping windows, one active), a window (a column + a drag handle around a title row + a close button + a grip) |
| Scene | the root, focus and navigation, pointer routing, layout pass, damage journal, painting | `scene.h`, `damage.h` |

A layer only uses the layers under it. The scene knows objects and classes, not
buttons; a button knows the box, not the scene's painting.

## A frame

1. Input arrives (the window's `on_input`) and goes to the scene: keys as actions
   (`lh_ui_scene_update`), the pointer by position (`lh_ui_scene_try_pointer_event`).
2. The object that takes it changes (a value, a focus, a text) and calls
   `lh_ui_object_invalidate`: its rectangle goes into the damage journal at once.
3. The window's paint: the scene lays out what is marked, then repaints only the
   damaged rectangles (`lh_ui_scene_paint_damage`), each object through its
   class's paint slot, into the painter.
4. The painter draws into the window's pixels (`lh_os_window_get_paint_pixels`);
   the window's backend shows them. The application draws the same way into a
   system window, a console's screen or a board's panel.

## The rules

- Colours, border, padding and shadow come from the style, nowhere else. A state
  with no colours of its own (pressed, hovered) looks normal.
- A part of a widget that looks different is a box with a style of its own
  (the slider's track and thumb, the keyboard's keys), not one more colour in the
  widget's style.
- A window inside a window is drawn by the engine (dialog, window stack, any
  composition); a window of the application is the system's (`lh_os_window_t`).
- One geometry for all of lh: the core's rectangle.
- What a backend provides is a contract (the painter, the window); lh/ui does not
  know which backend it got.

## Not there yet

- On the box still to come: `image_view`, `nine_slice`, `canvas`. Then the scene paints every object's box itself, and a
  widget's paint draws only its content.
- About 150 casts to 16 bits and clamps to `LH_S16_T_MIN .. MAX` left in 19 files
  from the old rectangle.
- The documentation of the older headers (`docs/cleanup.md` lists the debt).
- A backend that draws several application windows inside one screen waits for a
  need (an application of several windows on a console).
