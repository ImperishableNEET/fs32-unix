#ifndef UNIX_N32_PLATFORM_H
#define UNIX_N32_PLATFORM_H

#include <stdint.h>

unsigned platform_disk(unsigned write, unsigned sector, unsigned word_address, unsigned count);
int next_key(void);
void platform_idle(void);
void platform_poll(void);
void platform_halt(void) __attribute__((noreturn));
void console_init(void);
void terminal_put(unsigned byte);
unsigned terminal_cursor(void);

#endif
