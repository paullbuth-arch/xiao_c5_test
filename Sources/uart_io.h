/**
 * @file    uart_io.h
 * @brief   UART console I/O helpers.
 */
#ifndef UART_IO_H
#define UART_IO_H

#include <stdint.h>

void uprintf(const char *fmt, ...);
void uprintln(const char *s);
int  uread_char(uint32_t timeout_ms);
int  uread_line(char *buf, int max);

#endif /* UART_IO_H */
