/**
 * @file    tests.c
 * @brief   XIAO-C5 peripheral tests — all tests in one file.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#include "board.h"
#include "uart_io.h"
#include "tests.h"
#include <string.h>

#define IMU_ADDR 0x6A
#define IMU_OUT_TEMP_L 0x20   /* burst start: OUT_TEMP_L(0x20)..OUTZ_H_XL(0x2D) = 14 bytes */

/* ================================================================== */
/*  LED: PB12                                                         */
/* ================================================================== */
void test_led(void)
{
    uprintln("[LED] PB12 toggle x3...");
    for (int i = 0; i < 3; i++) {
        HAL_GPIO_TogglePin(HAL_GPIOB, HAL_GPIO_PIN_12);
        HAL_Delay(200);
        HAL_GPIO_TogglePin(HAL_GPIOB, HAL_GPIO_PIN_12);
        HAL_Delay(200);
    }
    uprintln("[LED] PASS");
}

/* ================================================================== */
/*  UART loopback (PA9->PA10 jumper required)                          */
/* ================================================================== */
void test_uart(void)
{
    uprintln("[UART] Loopback: jumper PA9->PA10 first!");
    const char *tx = "XIAO-C5";
    uint8_t rx[8] = {0};
    if (HAL_UART_Transmit(&g_uart, (const uint8_t *)tx, 7, 100) != HAL_OK) {
        uprintln("[UART] FAIL: TX"); return;
    }
    HAL_Delay(10);
    for (int i = 0; i < 7; i++) {
        if (HAL_UART_Receive(&g_uart, &rx[i], 1, 100) != HAL_OK) {
            uprintln("[UART] FAIL: RX timeout (jumper?)"); return;
        }
    }
    rx[7] = '\0';
    uprintf("[UART] %s\r\n", memcmp(tx, rx, 7) == 0 ? "PASS" : "FAIL");
}

/* ================================================================== */
/*  I2C2 scan (PB3/PB4, onboard IMU bus)                               */
/* ================================================================== */
void test_i2c(void)
{
    uprintln("[I2C] Scanning I2C2 (onboard)...");
    int found = 0;
    int imu_found = 0;
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (HAL_I2C_MASTER_PollForSlaveReady(&g_i2c2, (uint32_t)(a << 1), 10) == HAL_OK) {
            uprintf("[I2C]   0x%02X%s\r\n", a, a == IMU_ADDR ? " (LSM6DS3)" : "");
            found++;
            if (a == IMU_ADDR) imu_found = 1;
        }
    }
    uprintf("[I2C] %d device(s) found\r\n", found);
    uprintf("[I2C] IMU (0x%02X): %s\r\n", IMU_ADDR, imu_found ? "PASS" : "FAIL");
}

/* ================================================================== */
/*  IMU: WHO_AM_I + accel/gyro data                                    */
/* ================================================================== */
void test_imu(void)
{
    uprintln("[IMU] WHO_AM_I (reg 0x0F) @ 0x6A...");
    uint8_t val = 0;
    if (HAL_I2C_MASTER_MemRead(&g_i2c2, IMU_ADDR << 1, 0x0F, HAL_I2C_MEM_ADDR_8BIT,
                                &val, 1, 100) != HAL_OK) {
        uprintln("[IMU] FAIL: I2C error"); return;
    }
    uprintf("[IMU] %s: 0x%02X\r\n", val == 0x6A ? "PASS" : "FAIL", val);

    if (val == 0x6A) {
        /* Configure IMU: CTRL3_C — BDU=1, IF_INC=1 */
        uint8_t ctrl3 = 0x44;
        if (HAL_I2C_MASTER_MemWrite(&g_i2c2, IMU_ADDR << 1, 0x12, HAL_I2C_MEM_ADDR_8BIT,
                                     &ctrl3, 1, 100) != HAL_OK) {
            uprintln("[IMU] FAIL: CTRL3_C write error"); return;
        }
        /* CTRL1_XL — accel ODR=104Hz, FS=2g */
        uint8_t ctrl1 = 0x40;
        if (HAL_I2C_MASTER_MemWrite(&g_i2c2, IMU_ADDR << 1, 0x10, HAL_I2C_MEM_ADDR_8BIT,
                                     &ctrl1, 1, 100) != HAL_OK) {
            uprintln("[IMU] FAIL: CTRL1_XL write error"); return;
        }
        /* CTRL2_G — gyro ODR=104Hz, FS=245dps */
        uint8_t ctrl2 = 0x40;
        if (HAL_I2C_MASTER_MemWrite(&g_i2c2, IMU_ADDR << 1, 0x11, HAL_I2C_MEM_ADDR_8BIT,
                                     &ctrl2, 1, 100) != HAL_OK) {
            uprintln("[IMU] FAIL: CTRL2_G write error"); return;
        }

        HAL_Delay(100);  /* wait for sensor to stabilize */

        uint8_t data[14] = {0};
        if (HAL_I2C_MASTER_MemRead(&g_i2c2, IMU_ADDR << 1, IMU_OUT_TEMP_L, HAL_I2C_MEM_ADDR_8BIT,
                                    data, 14, 200) == HAL_OK) {
            int16_t gx = (int16_t)(data[3] << 8 | data[2]);
            int16_t gy = (int16_t)(data[5] << 8 | data[4]);
            int16_t gz = (int16_t)(data[7] << 8 | data[6]);
            int16_t ax = (int16_t)(data[9] << 8 | data[8]);
            int16_t ay = (int16_t)(data[11] << 8 | data[10]);
            int16_t az = (int16_t)(data[13] << 8 | data[12]);
            uprintf("[IMU]   Gyro:  X=%d Y=%d Z=%d\r\n", gx, gy, gz);
            uprintf("[IMU]   Accel: X=%d Y=%d Z=%d\r\n", ax, ay, az);
            uprintf("[IMU]   Accel Z ~1g: %s\r\n",
                    (az > 8000 && az < 24000) ? "PASS" : "FAIL");
        } else {
            uprintln("[IMU] FAIL: data read error");
        }
    }
}

/* ================================================================== */
/*  ADC: CH0–CH4 (PA0–PA4)                                            */
/* ================================================================== */
void test_adc(void)
{
    uprintln("[ADC] Reading CH0-CH4...");
    int failures = 0;

    /* Re-apply analog mode to PA0-PA4: test_gpio() may have left D0-D3
       (PA0-PA3) as GPIO output, which would force those channels to ~0. */
    HAL_RCC_GPIOA_EnableClock();
    hal_gpio_config_t ag;
    ag.mode = HAL_GPIO_MODE_ANALOG; ag.speed = HAL_GPIO_SPEED_FREQ_LOW;
    ag.pull = HAL_GPIO_PULL_NO; ag.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    ag.init_state = HAL_GPIO_PIN_RESET;
    for (int i = 0; i <= 4; i++)
        HAL_GPIO_Init(HAL_GPIOA, (uint32_t)(1UL << i), &ag);

    for (int ch = 0; ch < 5; ch++) {
        /* Configure channel while ADC is idle */
        hal_adc_channel_config_t cc;
        memset(&cc, 0, sizeof(cc));
        cc.group = HAL_ADC_GROUP_REGULAR;
        cc.sequencer_rank = 1;
        cc.sampling_time = HAL_ADC_SAMPLING_TIME_289CYCLES;
        cc.input_mode = HAL_ADC_IN_SINGLE_ENDED;

        if (HAL_ADC_SetConfigChannel(&g_adc, (hal_adc_channel_t)ch, &cc) != HAL_OK) {
            uprintf("[ADC]   CH%d: FAIL (cfg)\r\n", ch); failures++; continue;
        }

        /* Start ADC, calibrate (first channel only), then convert */
        if (HAL_ADC_Start(&g_adc) != HAL_OK) {
            uprintf("[ADC]   CH%d: FAIL (start)\r\n", ch); failures++; continue;
        }
        if (ch == 0) {
            if (HAL_ADC_Calibrate(&g_adc) != HAL_OK) {
                uprintf("[ADC]   CH%d: FAIL (calibrate)\r\n", ch); failures++;
                HAL_ADC_Stop(&g_adc); continue;
            }
        }
        if (HAL_ADC_REG_StartConv(&g_adc) != HAL_OK) {
            uprintf("[ADC]   CH%d: FAIL (start conv)\r\n", ch); failures++;
            HAL_ADC_Stop(&g_adc); continue;
        }
        if (HAL_ADC_REG_PollForConv(&g_adc, 100) == HAL_OK) {
            int32_t v = HAL_ADC_REG_ReadConversionData(&g_adc);
            uint32_t mv = ((uint32_t)v * 3300) / 4095;
            uprintf("[ADC]   CH%d (PA%d): %ld (%lu mV)\r\n", ch, ch, (long)v, (unsigned long)mv);
            /* Saturated full-scale signals overrange / a misconfigured channel
               (e.g. pin shorted to VDD). A near-0 reading is acceptable: a
               floating input, or CH4 (PA4) with BAT_EN low reads ~0. */
            if (v >= 4095) { uprintf("[ADC]   CH%d: FAIL (saturated)\r\n", ch); failures++; }
        } else {
            uprintf("[ADC]   CH%d: FAIL (timeout)\r\n", ch); failures++;
        }
        HAL_ADC_Stop(&g_adc);
    }
    uprintf("[ADC] %s (%d failure(s))\r\n", failures ? "FAIL" : "PASS", failures);
}

/* ================================================================== */
/*  PWM: PA8 TIM1_CH1 1kHz 50%, 3 seconds                            */
/* ================================================================== */
void test_pwm(void)
{
    uprintln("[PWM] PA8 TIM1_CH1 1kHz 50%, 3s...");
    if (HAL_TIM_Start(&g_tim) != HAL_OK) { uprintln("[PWM] FAIL: start"); return; }
    if (HAL_TIM_OC_StartChannel(&g_tim, HAL_TIM_CHANNEL_1) != HAL_OK) {
        uprintln("[PWM] FAIL: ch"); HAL_TIM_Stop(&g_tim); return;
    }
    HAL_Delay(3000);
    HAL_TIM_OC_StopChannel(&g_tim, HAL_TIM_CHANNEL_1);
    HAL_TIM_Stop(&g_tim);
    uprintln("[PWM] PASS");
}

/* ================================================================== */
/*  FDCAN2 internal loopback                                           */
/* ================================================================== */
void test_can(void)
{
    uprintln("[CAN] FDCAN2 internal loopback...");
    uprintln("[CAN] NOTE: internal loopback only; external transceiver path not tested");
    if (HAL_FDCAN_Start(&g_fdcan) != HAL_OK) { uprintln("[CAN] FAIL: start"); return; }

    hal_fdcan_tx_header_t tx;
    memset(&tx, 0, sizeof(tx));
    tx.b.identifier = 0x123;
    tx.b.identifier_type = HAL_FDCAN_ID_STANDARD;
    tx.b.frame_type = HAL_FDCAN_FRAME_DATA;
    tx.b.data_length = HAL_FDCAN_DATA_LEN_CAN_FDCAN_8_BYTE;
    tx.b.frame_format = HAL_FDCAN_HEADER_FRAME_FORMAT_CAN;
    tx.b.bit_rate_switch = HAL_FDCAN_BIT_RATE_SWITCH_OFF;
    tx.b.event_fifo_control = HAL_FDCAN_TX_EVENTS_FIFO_DISCARD;

    uint8_t tx_data[8] = {0xDE, 0xAD, 0xBE, 0xEF, 0xCA, 0xFE, 0x00, 0x42};
    if (HAL_FDCAN_ReqTransmitMsgFromFIFOQ(&g_fdcan, &tx, tx_data) != HAL_OK) {
        uprintln("[CAN] FAIL: TX"); HAL_FDCAN_Stop(&g_fdcan); return;
    }

    HAL_Delay(50);
    hal_fdcan_rx_header_t rx;
    uint8_t rx_data[8] = {0};
    if (HAL_FDCAN_GetReceivedMessage(&g_fdcan, HAL_FDCAN_RX_FIFO_0, &rx, rx_data) != HAL_OK) {
        uprintln("[CAN] FAIL: RX"); HAL_FDCAN_Stop(&g_fdcan); return;
    }

    uprintf("[CAN] %s: ID=0x%lX\r\n",
            (rx.b.identifier == 0x123 && memcmp(tx_data, rx_data, 8) == 0) ? "PASS" : "FAIL",
            (unsigned long)rx.b.identifier);
    HAL_FDCAN_Stop(&g_fdcan);
}

/* ================================================================== */
/*  FDCAN2 two-board interconnect (master/slave ping-pong)            */
/*  Wiring: board1 CANH--board2 CANH, CANL--CANL, GND--GND;          */
/*  120 ohm at each end if the boards have no onboard termination.    */
/*  Run `can_slave` on the OTHER board first, then `can_master` here. */
/* ================================================================== */
#define CAN_PING_ID  0x200
#define CAN_PONG_ID  0x201

static int can_send_frame(uint32_t id, const uint8_t data[8])
{
    hal_fdcan_tx_header_t tx;
    memset(&tx, 0, sizeof(tx));
    tx.b.identifier = id;
    tx.b.identifier_type = HAL_FDCAN_ID_STANDARD;
    tx.b.frame_type = HAL_FDCAN_FRAME_DATA;
    tx.b.data_length = HAL_FDCAN_DATA_LEN_CAN_FDCAN_8_BYTE;
    tx.b.frame_format = HAL_FDCAN_HEADER_FRAME_FORMAT_CAN;
    tx.b.bit_rate_switch = HAL_FDCAN_BIT_RATE_SWITCH_OFF;
    tx.b.event_fifo_control = HAL_FDCAN_TX_EVENTS_FIFO_DISCARD;
    return HAL_FDCAN_ReqTransmitMsgFromFIFOQ(&g_fdcan, &tx, data) == HAL_OK;
}

static int can_recv_frame(uint32_t expect_id, uint8_t out[8], uint32_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();
    while ((uint32_t)(HAL_GetTick() - t0) < timeout_ms) {
        hal_fdcan_rx_header_t rx;
        uint8_t buf[8] = {0};
        if (HAL_FDCAN_GetReceivedMessage(&g_fdcan, HAL_FDCAN_RX_FIFO_0, &rx, buf) == HAL_OK) {
            if (rx.b.identifier == expect_id) {
                if (out) memcpy(out, buf, 8);
                return 1;
            }
            /* different id — discard and keep waiting */
        }
    }
    return 0;
}

void test_can_master(void)
{
    uprintln("[CAN-M] two-board master: start can_slave on the other board first!");
    if (board_fdcan_set_mode(HAL_FDCAN_MODE_NORMAL) != HAL_OK) {
        uprintln("[CAN-M] FAIL: mode switch");
        board_fdcan_set_mode(HAL_FDCAN_MODE_INTERNAL_LOOPBACK); return;
    }
    if (HAL_FDCAN_Start(&g_fdcan) != HAL_OK) {
        uprintln("[CAN-M] FAIL: start");
        board_fdcan_set_mode(HAL_FDCAN_MODE_INTERNAL_LOOPBACK); return;
    }
    HAL_Delay(200);
    uint8_t ping[8] = {'P','I','N','G',0,0,0,0};
    uint8_t rx[8] = {0};
    int ok = 0;
    uint32_t t0 = HAL_GetTick();
    uprintln("[CAN-M] pinging for up to 10s, waiting for PONG...");
    while (!ok && (uint32_t)(HAL_GetTick() - t0) < 10000) {
        if (!can_send_frame(CAN_PING_ID, ping)) { uprintln("[CAN-M] FAIL: TX"); break; }
        if (can_recv_frame(CAN_PONG_ID, rx, 1000)) {
            uprintf("[CAN-M] got PONG: %c%c%c%c\r\n", rx[0], rx[1], rx[2], rx[3]);
            ok = 1;
        }
    }
    uprintf("[CAN-M] %s\r\n", ok ? "PASS" : "FAIL (no slave? run can_slave on the other board)");
    HAL_FDCAN_Stop(&g_fdcan);
    board_fdcan_set_mode(HAL_FDCAN_MODE_INTERNAL_LOOPBACK);
}

void test_can_slave(void)
{
    uprintln("[CAN-S] two-board slave: listening for PING, will reply PONG");
    if (board_fdcan_set_mode(HAL_FDCAN_MODE_NORMAL) != HAL_OK) {
        uprintln("[CAN-S] FAIL: mode switch");
        board_fdcan_set_mode(HAL_FDCAN_MODE_INTERNAL_LOOPBACK); return;
    }
    if (HAL_FDCAN_Start(&g_fdcan) != HAL_OK) {
        uprintln("[CAN-S] FAIL: start");
        board_fdcan_set_mode(HAL_FDCAN_MODE_INTERNAL_LOOPBACK); return;
    }
    uint8_t pong[8] = {'P','O','N','G',0,0,0,0};
    int replied = 0;
    uint32_t t0 = HAL_GetTick();
    uprintln("[CAN-S] listening for PING for up to 12s...");
    while ((uint32_t)(HAL_GetTick() - t0) < 12000) {
        uint8_t rx[8] = {0};
        if (can_recv_frame(CAN_PING_ID, rx, 1000)) {
            uprintf("[CAN-S] got PING: %c%c%c%c -> replying PONG\r\n", rx[0], rx[1], rx[2], rx[3]);
            can_send_frame(CAN_PONG_ID, pong);
            replied = 1;
        }
    }
    uprintf("[CAN-S] %s\r\n", replied ? "PASS (replied to ping)" : "FAIL (no ping from master)");
    HAL_FDCAN_Stop(&g_fdcan);
    board_fdcan_set_mode(HAL_FDCAN_MODE_INTERNAL_LOOPBACK);
}

/* ================================================================== */
/*  GPIO: toggle connector pins D0-D15                                */
/*  NOTE: D4/D5 = I2C1, D6/D7 = USART1 (console), D11-D14 = FDCAN,   */
/*        D15 = CAN standby. D6/D7 MUST be skipped — reconfiguring   */
/*        the UART TX/RX pins as GPIO output kills the console and   */
/*        leaves the command loop unable to receive input.           */
/* ================================================================== */
static const struct { hal_gpio_t port; uint32_t pin; const char *name; uint8_t skip; } gpio_pins[] = {
    { HAL_GPIOA, HAL_GPIO_PIN_0,  "D0/PA0",   0 },   /* ADC */
    { HAL_GPIOA, HAL_GPIO_PIN_1,  "D1/PA1",   0 },   /* ADC */
    { HAL_GPIOA, HAL_GPIO_PIN_2,  "D2/PA2",   0 },   /* ADC */
    { HAL_GPIOA, HAL_GPIO_PIN_3,  "D3/PA3",   0 },   /* ADC */
    { HAL_GPIOB, HAL_GPIO_PIN_7,  "D4/PB7",   0 },   /* I2C1 SDA */
    { HAL_GPIOB, HAL_GPIO_PIN_6,  "D5/PB6",   0 },   /* I2C1 SCL */
    { HAL_GPIOA, HAL_GPIO_PIN_9,  "D6/PA9",   1 },   /* USART1 TX — console, skip */
    { HAL_GPIOA, HAL_GPIO_PIN_10, "D7/PA10",  1 },   /* USART1 RX — console, skip */
    { HAL_GPIOA, HAL_GPIO_PIN_15, "D8/PA15",  0 },   /* GPIO */
    { HAL_GPIOB, HAL_GPIO_PIN_0,  "D9/PB0",   0 },   /* GPIO */
    { HAL_GPIOB, HAL_GPIO_PIN_15, "D10/PB15", 0 },   /* GPIO */
    { HAL_GPIOB, HAL_GPIO_PIN_8,  "D11/PB8",  0 },   /* FDCAN1 RX */
    { HAL_GPIOB, HAL_GPIO_PIN_9,  "D12/PB9",  0 },   /* FDCAN1 TX */
    { HAL_GPIOB, HAL_GPIO_PIN_5,  "D13/PB5",  0 },   /* FDCAN2 RX */
    { HAL_GPIOB, HAL_GPIO_PIN_13, "D14/PB13", 0 },   /* FDCAN2 TX */
    { HAL_GPIOB, HAL_GPIO_PIN_14, "D15/PB14", 0 },   /* CAN standby */
};

void test_gpio(void)
{
    int n = sizeof(gpio_pins) / sizeof(gpio_pins[0]);
    int skipped = 0;
    uprintf("[GPIO] Toggling %d pins (console pins skipped)...\r\n", n);
    HAL_RCC_GPIOA_EnableClock();
    HAL_RCC_GPIOB_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_OUTPUT; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.init_state = HAL_GPIO_PIN_RESET;
    for (int i = 0; i < n; i++) {
        if (gpio_pins[i].skip) {
            uprintf("[GPIO]   %s SKIP (console/UART)\r\n", gpio_pins[i].name);
            skipped++;
            continue;
        }
        HAL_GPIO_Init(gpio_pins[i].port, gpio_pins[i].pin, &g);
        HAL_GPIO_WritePin(gpio_pins[i].port, gpio_pins[i].pin, HAL_GPIO_PIN_SET);
        HAL_Delay(50);
        HAL_GPIO_WritePin(gpio_pins[i].port, gpio_pins[i].pin, HAL_GPIO_PIN_RESET);
        uprintf("[GPIO]   %s\r\n", gpio_pins[i].name);
    }
    uprintf("[GPIO] PASS (%d skipped)\r\n", skipped);
}

/* ================================================================== */
/*  Battery: PE2 enable + PA4/ADC CH4 sense                            */
/*  NOTE: Vbat is reported as raw_mV * 2, assuming a 1:1 divider       */
/*  (R-top == R-bottom). Confirm the ratio against the XIAO-C5         */
/*  schematic before trusting the absolute Vbat value.                 */
/* ================================================================== */
void test_battery(void)
{
    uprintln("[BAT] Enable PE2, read PA4/CH4...");
    HAL_RCC_GPIOE_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_OUTPUT; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.init_state = HAL_GPIO_PIN_SET;  /* BAT_EN = HIGH */
    HAL_GPIO_Init(HAL_GPIOE, HAL_GPIO_PIN_2, &g);

    HAL_Delay(100);  /* settle */

    /* Configure channel while ADC is idle */
    hal_adc_channel_config_t cc;
    memset(&cc, 0, sizeof(cc));
    cc.group = HAL_ADC_GROUP_REGULAR;
    cc.sequencer_rank = 1;
    cc.sampling_time = HAL_ADC_SAMPLING_TIME_289CYCLES;
    cc.input_mode = HAL_ADC_IN_SINGLE_ENDED;
    if (HAL_ADC_SetConfigChannel(&g_adc, HAL_ADC_CHANNEL_4, &cc) != HAL_OK) {
        uprintln("[BAT] FAIL: channel cfg"); return;
    }

    if (HAL_ADC_Start(&g_adc) != HAL_OK) { uprintln("[BAT] FAIL: adc start"); return; }
    if (HAL_ADC_Calibrate(&g_adc) != HAL_OK) {
        uprintln("[BAT] FAIL: calibrate"); HAL_ADC_Stop(&g_adc); return;
    }
    if (HAL_ADC_REG_StartConv(&g_adc) != HAL_OK) {
        uprintln("[BAT] FAIL: start conv"); HAL_ADC_Stop(&g_adc); return;
    }
    if (HAL_ADC_REG_PollForConv(&g_adc, 100) == HAL_OK) {
        int32_t v = HAL_ADC_REG_ReadConversionData(&g_adc);
        uint32_t mv = ((uint32_t)v * 3300) / 4095;
        uprintf("[BAT]   Raw=%ld  Vbat=%lu mV\r\n", (long)v, (unsigned long)(mv * 2));
        uprintf("[BAT]   %s\r\n", mv > 100 ? "PASS (battery detected)" : "SKIP (no battery)");
    } else {
        uprintln("[BAT] FAIL: timeout");
    }
    HAL_ADC_Stop(&g_adc);

    /* Disable BAT_EN */
    HAL_GPIO_WritePin(HAL_GPIOE, HAL_GPIO_PIN_2, HAL_GPIO_PIN_RESET);
}

/* ================================================================== */
/*  Run all + Help                                                     */
/* ================================================================== */
void run_all_tests(void)
{
    uprintln("\r\n======== Running All Tests ========\r\n");
    uprintln("[NOTE] UART test requires PA9->PA10 jumper\r\n");
    test_led();
    test_i2c();
    test_imu();
    test_adc();
    test_battery();
    test_pwm();
    test_can();
    test_gpio();
    test_uart();
    uprintln("\r\n======== All Tests Done ========\r\n");
}

/* ================================================================== */
/*  Boot self-check: NON-INVASIVE only.                               */
/*  Runs on every power-on. Deliberately does NOT drive header GPIO,  */
/*  the IMU heater (PA8/PWM), CAN TX, the battery enable (PE2), or    */
/*  UART loopback - those need an explicit 'all' (see the warning it  */
/*  prints) so a customer with external hardware attached stays safe. */
/* ================================================================== */
void run_boot_selfcheck(void)
{
    uprintln("\r\n======== Boot Self-Check (non-invasive) ========\r\n");
    test_led();
    test_i2c();
    test_imu();
    test_adc();
    uprintln("\r\n======== Boot Self-Check Done ========\r\n");
    uprintln("[NOTE] Type 'all' to run the FULL test set.");
    uprintln("[NOTE] WARNING: 'all' drives header pins D0-D15, the IMU");
    uprintln("[NOTE] heater (PA8), CAN TX, and the battery enable (PE2).");
    uprintln("[NOTE] Disconnect external hardware from the header first.");
    uprintln("[NOTE] Type 'help' for the command list.\r\n");
}

void print_help(void)
{
    uprintln("\r\nXIAO-C5 Test Commands:");
    uprintln("  help    - This help");
    uprintln("  all     - Run all tests");
    uprintln("  led     - LED PB12 toggle");
    uprintln("  uart    - UART loopback (jumper PA9->PA10)");
    uprintln("  i2c     - I2C2 scan");
    uprintln("  imu     - IMU WHO_AM_I + accel/gyro");
    uprintln("  adc     - ADC CH0-CH4");
    uprintln("  battery - Battery PE2+PA4");
    uprintln("  pwm     - PWM PA8 1kHz 3s");
    uprintln("  can       - FDCAN2 internal loopback (one-board)");
    uprintln("  can_master - two-board CAN master (ping/pong)");
    uprintln("  can_slave  - two-board CAN slave (replies pong)");
    uprintln("  gpio    - Toggle GPIOs");
    uprintln("");
    uprintln("NOTE: 'all'/'pwm'/'can_master'/'gpio' drive external pins -");
    uprintln("      disconnect external hardware first. On power-on only a");
    uprintln("      non-invasive self-check runs.");
    uprintln("");
}
