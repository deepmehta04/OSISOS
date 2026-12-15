#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

/* VGA console scrollback.
 *
 * PageUp / Up arrow     scroll one screen (or one line) back
 * PageDown / Down arrow  scroll forward toward the live screen
 *
 * The text console is 80x25; every scrolled-off line is kept in a ring
 * buffer. Typing any regular key returns to the live screen.
 */

#define CONSOLE_WIDTH   80
#define CONSOLE_HEIGHT  25
#define CONSOLE_HISTORY 256

/* Set by the keyboard ISR, consumed by console_poll_scroll() in the shell. */
extern volatile int console_scroll_delta;

void console_save_line(uint16_t* row);
void console_key_pressed(void);
void console_poll_scroll(void);

#endif
