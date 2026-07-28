/**
 * @file    uart_io.c
 * @brief   UART console I/O helpers.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#include "board.h"
#include "uart_io.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

/* NOTE: newlib nano (--specs=nano.specs) -> no %f support; floating
   conversions print garbage. Keep formats to %d/%ld/%lu/%x/%s/%c. */
void uprintf(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (len < 0) return;
    if (len > (int)(sizeof(buf) - 1)) len = (int)(sizeof(buf) - 1);
    if (len > 0)
        HAL_UART_Transmit(&g_uart, (const uint8_t *)buf, (uint32_t)len, 1000);
}

void uprintln(const char *s)
{
    HAL_UART_Transmit(&g_uart, (const uint8_t *)s, (uint32_t)strlen(s), 1000);
    HAL_UART_Transmit(&g_uart, (const uint8_t *)"\r\n", 2, 100);
}

/* Called each idle slice while uread_line() waits for input. Weak no-op
   default; main.c overrides it to drive the user-LED heartbeat. */
__attribute__((weak)) void console_idle_hook(void) { }

int uread_char(uint32_t timeout_ms)
{
    uint8_t c;
    if (HAL_UART_Receive(&g_uart, &c, 1, timeout_ms) == HAL_OK) return c;
    return -1;
}

int uread_line(char *buf, int max)
{
    int i = 0;
    while (i < max - 1) {
        int c = uread_char(50);   /* 50 ms slices, not a 100% CPU spin */
        console_idle_hook();      /* heartbeat while waiting for input */
        if (c < 0) continue;
        if (c == '\r' || c == '\n') { uprintf("\r\n"); break; }
        if (c == '\b' || c == 127) { if (i > 0) { i--; uprintf("\b \b"); } continue; }
        buf[i++] = (char)c;
        uint8_t echo = (uint8_t)c;
        HAL_UART_Transmit(&g_uart, &echo, 1, 100);
    }
    buf[i] = '\0';
    return i;
}
