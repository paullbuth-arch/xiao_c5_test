/**
 * @file    board.h
 * @brief   XIAO-C5 board peripheral handles and init declarations.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#ifndef BOARD_H
#define BOARD_H

#include "stm32c5xx_hal.h"
#include "stm32_hal.h"
#include "stm32c5xx_ll_i2c.h"
#include <string.h>

/* --- Peripheral handles (extern) --- */
extern hal_uart_handle_t  g_uart;
extern hal_i2c_handle_t   g_i2c2;
extern hal_adc_handle_t   g_adc;
extern hal_tim_handle_t   g_tim;
extern hal_fdcan_handle_t g_fdcan;

/* --- Init functions --- */
void board_clock_init(void);
void board_uart_init(void);
void board_led_init(void);
void board_i2c_init(void);
void board_adc_init(void);
void board_tim_init(void);
void board_fdcan_init(void);
hal_status_t board_fdcan_set_mode(hal_fdcan_mode_t mode);

void Error_Handler(void);
void fatal_blink(void);

#endif /* BOARD_H */
