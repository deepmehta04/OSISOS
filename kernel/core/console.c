/*
 * console.c - scrollback for the VGA text console.
 *
 * terminal_scroll() hands us the row that is about to be overwritten. We
 * store it in a ring buffer. When the user asks to scroll, the visible
 * screen is replaced with a slice of history. Scrolling back to position 0
 * restores the live screen, so normal output continues to work.
 */
#include "console.h"
#include <stdbool.h>
#include <stddef.h>

extern uint16_t* terminal_buffer;
extern size_t terminal_row, terminal_col;

volatile int console_scroll_delta = 0;

static uint16_t history[CONSOLE_HISTORY][CONSOLE_WIDTH];
static int history_head = 0;
static int history_count = 0;

static uint16_t live_screen[CONSOLE_HEIGHT][CONSOLE_WIDTH];
static int scroll_lines = 0;          /* how many lines back from the live bottom */
static bool scroll_active = false;

void console_save_line(uint16_t* row) {
    for (int x = 0; x < CONSOLE_WIDTH; x++)
        history[history_head][x] = row[x];
    history_head = (history_head + 1) % CONSOLE_HISTORY;
    if (history_count < CONSOLE_HISTORY) history_count++;
}

static void snapshot_live(void) {
    for (int y = 0; y < CONSOLE_HEIGHT; y++)
        for (int x = 0; x < CONSOLE_WIDTH; x++)
            live_screen[y][x] = terminal_buffer[y * CONSOLE_WIDTH + x];
}

static void draw_history_window(void) {
    /* Show the last CONSOLE_HEIGHT lines ending at (history_count - scroll_lines). */
    int end = history_count - scroll_lines;
    if (end < CONSOLE_HEIGHT) end = CONSOLE_HEIGHT;
    for (int y = 0; y < CONSOLE_HEIGHT; y++) {
        int line = end - CONSOLE_HEIGHT + y;    /* 0 = oldest known line */
        for (int x = 0; x < CONSOLE_WIDTH; x++) {
            uint16_t v;
            if (line >= 0 && line < history_count) {
                int idx = (history_head - history_count + line + CONSOLE_HISTORY) % CONSOLE_HISTORY;
                v = history[idx][x];
            } else {
                v = (uint16_t)' ' | (uint16_t)0x0F << 8;
            }
            terminal_buffer[y * CONSOLE_WIDTH + x] = v;
        }
    }
}

static void restore_live(void) {
    for (int y = 0; y < CONSOLE_HEIGHT; y++)
        for (int x = 0; x < CONSOLE_WIDTH; x++)
            terminal_buffer[y * CONSOLE_WIDTH + x] = live_screen[y][x];
}

void console_poll_scroll(void) {
    int delta = console_scroll_delta;
    console_scroll_delta = 0;
    if (delta == 0 || history_count == 0) return;

    if (!scroll_active) { snapshot_live(); scroll_active = true; }

    int step = (delta > 0) ? 1 : -1;
    int amount = delta > 0 ? delta : -delta;
    if (amount > CONSOLE_HEIGHT) amount = CONSOLE_HEIGHT; /* PageUp/Down = one screen */
    scroll_lines += step * amount;
    if (scroll_lines < 0) scroll_lines = 0;
    if (scroll_lines > history_count) scroll_lines = history_count;

    if (scroll_lines == 0) {
        restore_live();
        scroll_active = false;
    } else {
        draw_history_window();
    }
}

/* Called by the keyboard ISR when a normal key is pressed. */
void console_key_pressed(void) {
    if (scroll_active) {
        restore_live();
        scroll_active = false;
        scroll_lines = 0;
    }
}
