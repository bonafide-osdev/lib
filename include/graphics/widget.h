// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

// this is the header file for libwidget, which has what windows are usually made of
// all the functions should be prefixed widget_

// A window has one widget in it, which is usually rows or columns of others. They're as large as what's in them needs, and
// those that can grow share whatever else there is. The program makes them all, and then widget_run calls its functions when
// something's done to them. All of this is for one thread to use

#ifndef _WIDGET_H
#define _WIDGET_H

#include "sys/types.h"
#include "draw/draw.h"

typedef struct widget_s widget;
typedef struct widget_window_s widget_window;
// Something was done to this. data is what was given with the function (which can be NULL, for all of these)
typedef void (*widget_function)(widget *w, void *data);

// This is before any of the others. (auth_init_connect has to be before it.) false: there's nothing here that shows windows
bool widget_open(void);

// ---- Windows ----
// Everything in it goes with it. NULL: there's no memory for it. (What was to be in it is freed)
widget_window *widget_window_new(const char *title, widget *in);
// (This can be done in any of the functions. It's really freed once that has returned)
void widget_window_free(widget_window *window);
void widget_window_title(widget_window *window, const char *title);
// What to do when someone wants it closed. If there isn't one, it's freed
void widget_window_closing(widget_window *window, void (*closing)(widget_window *window, void *data), void *data);
// Escape does what this button does (when nothing else wants it)
void widget_window_escape(widget_window *window, widget *button);
widget_window *widget_window_of(const widget *w); // (NULL: it isn't in one yet)

// Do what's asked until there are no windows, or widget_stop. false: the session has gone
bool widget_run(void);
void widget_stop(void);

// ---- Putting them together ----
// (All that make one return NULL if there's no memory. Adding NULL to something frees that too, and then it's NULL when it's
// put in a window, so only that has to be looked at)
widget *widget_rows(void); // from the top down
widget *widget_columns(void); // from the left
widget *widget_add(widget *to, widget *w); // Returns to
widget *widget_grow(widget *w, bool wide, bool high); // It gets some of the room that's left. Returns w
widget *widget_space(void); // Nothing, that grows. (It moves the rest to the other end)

// ---- What there is ----
// (Ctrl-C copies what's in one that has the keyboard, and Ctrl-V puts what was copied in a line that's typed in)
widget *widget_label(const char *text);
void widget_label_set(widget *label, const char *text);

widget *widget_button(const char *text, widget_function pressed, void *data);

// A box with a tick in it, or not
widget *widget_tick(const char *text, bool ticked, widget_function changed, void *data);
bool widget_ticked(const widget *tick);

// A line to type in, with room to see this many characters. entered: when enter's hit there
widget *widget_entry(const char *text, int columns, widget_function changed, widget_function entered, void *data);
const char *widget_entry_text(const widget *entry); // (until it's changed)
void widget_entry_set(widget *entry, const char *text);

// Some lines of text, one of which can be chosen. opened: when enter's hit on one
widget *widget_list(int columns, int rows, widget_function chosen, widget_function opened, void *data);
bool widget_list_add(widget *list, const char *text); // at the end. false: there's no memory
void widget_list_clear(widget *list);
int widget_list_chosen(const widget *list); // (from 0. -1: none is)
void widget_list_choose(widget *list, int which);
const char *widget_list_text(const widget *list, int which); // (NULL: there isn't one)

// A row of menus. They open inside of the window, so it has to be large enough
widget *widget_menus(void);
// Each item goes in the last menu. (These return menus, as widget_add does)
widget *widget_menu(widget *menus, const char *title);
widget *widget_menu_item(widget *menus, const char *text, widget_function pressed, void *data);

// ---- For any of them ----
void widget_enable(widget *w, bool enabled); // It can't be used if it isn't
void widget_focus(widget *w); // Keys are for this one now

#endif
