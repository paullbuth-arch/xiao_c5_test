/**
 * @file    main.c
 * @brief   XIAO-C5 test firmware — command parser only.
 */
#include "board.h"
#include "uart_io.h"
#include "tests.h"
#include <string.h>

int main(void)
{
    if (HAL_Init() != HAL_OK) Error_Handler();

    board_clock_init();
    board_uart_init();
    board_led_init();
    board_i2c_init();
    board_adc_init();
    board_tim_init();
    board_fdcan_init();

    uprintln("\r\n======================================");
    uprintln("  XIAO-C5 Bare-Metal Peripheral Test");
    uprintln("  SYSCLK: 144 MHz  UART: 115200 8N1");
    uprintln("======================================");

    run_all_tests();

    char cmd[32];
    while (1) {
        uprintf("> ");
        int len = uread_line(cmd, sizeof(cmd));
        if (len == 0) continue;
        if      (strcmp(cmd, "help")    == 0) print_help();
        else if (strcmp(cmd, "all")     == 0) run_all_tests();
        else if (strcmp(cmd, "led")     == 0) test_led();
        else if (strcmp(cmd, "uart")    == 0) test_uart();
        else if (strcmp(cmd, "i2c")     == 0) test_i2c();
        else if (strcmp(cmd, "imu")     == 0) test_imu();
        else if (strcmp(cmd, "adc")     == 0) test_adc();
        else if (strcmp(cmd, "battery") == 0) test_battery();
        else if (strcmp(cmd, "pwm")     == 0) test_pwm();
        else if (strcmp(cmd, "can")     == 0) test_can();
        else if (strcmp(cmd, "can_master") == 0) test_can_master();
        else if (strcmp(cmd, "can_slave") == 0) test_can_slave();
        else if (strcmp(cmd, "gpio")    == 0) test_gpio();
        else uprintf("? '%s'\r\n", cmd);
    }
}

void Error_Handler(void) { __disable_irq(); while (1); }
