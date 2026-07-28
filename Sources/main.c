/**
 * @file    main.c
 * @brief   XIAO-C5 test firmware - init, boot self-check, command parser.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#include "board.h"
#include "uart_io.h"
#include "tests.h"
#include <string.h>

/* Console is usable once board_uart_init() succeeds. Error_Handler()
   prints a diagnostic only after this point; earlier failures (e.g.
   clock setup) can only blink the LED. */
static int g_uart_ready = 0;

/* Heartbeat state, driven from console_idle_hook() while the command
   loop waits for input. */
static uint32_t g_last_heartbeat_tick;
static int g_heartbeat_state;

int main(void)
{
    if (HAL_Init() != HAL_OK) Error_Handler();

    board_clock_init();
    board_uart_init();
    g_uart_ready = 1;  /* console usable for diagnostics from here */
    board_led_init();
    board_i2c_init();
    board_adc_init();
    board_tim_init();
    board_fdcan_init();

    uprintln("\r\n======================================");
    uprintln("  XIAO-C5 Bare-Metal Peripheral Test");
    uprintln("  SYSCLK: 144 MHz  UART: 115200 8N1");
    uprintln("======================================");

    /* Power-on: non-invasive self-check only. The full test set
       (GPIO toggle, IMU heater/PWM, CAN, battery enable, UART loopback)
       is opt-in via the 'all' command so a customer with external
       hardware attached is not surprised. */
    run_boot_selfcheck();

    /* Heartbeat baseline: LED off (active-low -> SET = off). */
    g_heartbeat_state = 1;
    HAL_GPIO_WritePin(HAL_GPIOB, HAL_GPIO_PIN_12, HAL_GPIO_PIN_SET);
    g_last_heartbeat_tick = HAL_GetTick();

    char cmd[32];
    while (1) {
        uprintf("> ");
        int len = uread_line(cmd, sizeof(cmd));
        if (len == 0) continue;
        if      (strcmp(cmd, "help")      == 0) print_help();
        else if (strcmp(cmd, "all")       == 0) run_all_tests();
        else if (strcmp(cmd, "led")       == 0) test_led();
        else if (strcmp(cmd, "uart")      == 0) test_uart();
        else if (strcmp(cmd, "i2c")       == 0) test_i2c();
        else if (strcmp(cmd, "imu")       == 0) test_imu();
        else if (strcmp(cmd, "adc")       == 0) test_adc();
        else if (strcmp(cmd, "battery")   == 0) test_battery();
        else if (strcmp(cmd, "pwm")       == 0) test_pwm();
        else if (strcmp(cmd, "can")       == 0) test_can();
        else if (strcmp(cmd, "can_master")== 0) test_can_master();
        else if (strcmp(cmd, "can_slave") == 0) test_can_slave();
        else if (strcmp(cmd, "gpio")      == 0) test_gpio();
        else uprintf("? '%s'\r\n", cmd);
    }
}

/* Called from uread_line() on every idle slice while waiting for input.
   Toggles the user LED (PB12) ~1 Hz so the board visibly stays alive
   without a serial connection. */
void console_idle_hook(void)
{
    if ((uint32_t)(HAL_GetTick() - g_last_heartbeat_tick) >= 500U) {
        g_heartbeat_state = !g_heartbeat_state;
        HAL_GPIO_WritePin(HAL_GPIOB, HAL_GPIO_PIN_12,
                          g_heartbeat_state ? HAL_GPIO_PIN_SET : HAL_GPIO_PIN_RESET);
        g_last_heartbeat_tick = HAL_GetTick();
    }
}

/* Halt forever with a fast blink on the user LED (PB12). Self-contained:
   it enables GPIOB and reconfigures PB12, so it still works if the fault
   happened before board init finished (HSI is always available at reset,
   so the GPIO clock can be turned on). Used by Error_Handler() and all
   fault handlers in stm32c5xx_it.c. */
void fatal_blink(void)
{
    HAL_RCC_GPIOB_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_OUTPUT; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.init_state = HAL_GPIO_PIN_RESET;
    HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_12, &g);
    for (;;) {
        HAL_GPIO_TogglePin(HAL_GPIOB, HAL_GPIO_PIN_12);
        for (volatile uint32_t d = 0; d < 300000U; d++) { }
    }
}

void Error_Handler(void)
{
    if (g_uart_ready) uprintln("[FATAL] init failure - halting (fast blink)");
    fatal_blink();
}
