/**
 * @file    uart_io.h
 * @brief   UART console I/O helpers.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#ifndef UART_IO_H
#define UART_IO_H

#include <stdint.h>

void uprintf(const char *fmt, ...);
void uprintln(const char *s);
int  uread_char(uint32_t timeout_ms);
int  uread_line(char *buf, int max);

/* Called each idle slice while uread_line() waits for input. Weak no-op
   default; main.c overrides it to drive the user-LED heartbeat. */
void console_idle_hook(void);

#endif /* UART_IO_H */
