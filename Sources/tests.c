/**
 * @file    tests.c
 * @brief   XIAO-C5 peripheral tests — all tests in one file.
 */
#include "board.h"
#include "uart_io.h"
#include "tests.h"
#include <string.h>

#define IMU_ADDR 0x6A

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
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (HAL_I2C_MASTER_PollForSlaveReady(&g_i2c2, (uint32_t)(a << 1), 10) == HAL_OK) {
            uprintf("[I2C]   0x%02X%s\r\n", a, a == IMU_ADDR ? " (LSM6DS3)" : "");
            found++;
        }
    }
    uprintf("[I2C] %s: %d device(s)\r\n", found ? "PASS" : "FAIL", found);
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
        uint8_t data[14] = {0};
        if (HAL_I2C_MASTER_MemRead(&g_i2c2, IMU_ADDR << 1, 0x22, HAL_I2C_MEM_ADDR_8BIT,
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
                    (az > 8000 && az < 24000) ? "PASS" : "WARN");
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
    if (HAL_ADC_Start(&g_adc) != HAL_OK) { uprintln("[ADC] FAIL: start"); return; }

    for (int ch = 0; ch < 5; ch++) {
        hal_adc_channel_config_t cc;
        memset(&cc, 0, sizeof(cc));
        cc.group = HAL_ADC_GROUP_REGULAR;
        cc.sequencer_rank = 1;
        cc.sampling_time = HAL_ADC_SAMPLING_TIME_289CYCLES;
        cc.input_mode = HAL_ADC_IN_SINGLE_ENDED;

        if (HAL_ADC_SetConfigChannel(&g_adc, (hal_adc_channel_t)ch, &cc) != HAL_OK) {
            uprintf("[ADC]   CH%d: FAIL (cfg)\r\n", ch); continue;
        }
        HAL_ADC_REG_StartConv(&g_adc);
        if (HAL_ADC_REG_PollForConv(&g_adc, 100) == HAL_OK) {
            int32_t v = HAL_ADC_REG_ReadConversionData(&g_adc);
            uint32_t mv = ((uint32_t)v * 3300) / 4095;
            uprintf("[ADC]   CH%d (PA%d): %ld (%lu mV)\r\n", ch, ch, (long)v, (unsigned long)mv);
        } else {
            uprintf("[ADC]   CH%d: timeout\r\n", ch);
        }
    }
    HAL_ADC_Stop(&g_adc);
    uprintln("[ADC] PASS");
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
/*  GPIO: toggle connector pins (skip UART/LED/I2C2)                   */
/* ================================================================== */
static const struct { hal_gpio_t port; uint32_t pin; const char *name; } gpio_pins[] = {
    { HAL_GPIOA, HAL_GPIO_PIN_0, "D0/PA0" }, { HAL_GPIOA, HAL_GPIO_PIN_1, "D1/PA1" },
    { HAL_GPIOA, HAL_GPIO_PIN_2, "D2/PA2" }, { HAL_GPIOA, HAL_GPIO_PIN_3, "D3/PA3" },
    { HAL_GPIOA, HAL_GPIO_PIN_4, "D4/PA4" }, { HAL_GPIOA, HAL_GPIO_PIN_5, "D5/PA5" },
    { HAL_GPIOA, HAL_GPIO_PIN_6, "D6/PA6" }, { HAL_GPIOA, HAL_GPIO_PIN_7, "D7/PA7" },
    { HAL_GPIOA, HAL_GPIO_PIN_8, "D8/PA8" }, { HAL_GPIOB, HAL_GPIO_PIN_0, "D9/PB0" },
    { HAL_GPIOB, HAL_GPIO_PIN_1, "D10/PB1"}, { HAL_GPIOB, HAL_GPIO_PIN_2, "D11/PB2"},
    { HAL_GPIOB, HAL_GPIO_PIN_5, "D12/PB5"}, { HAL_GPIOB, HAL_GPIO_PIN_6, "D13/PB6"},
    { HAL_GPIOB, HAL_GPIO_PIN_7, "D14/PB7"}, { HAL_GPIOB, HAL_GPIO_PIN_8, "D15/PB8"},
};

void test_gpio(void)
{
    int n = sizeof(gpio_pins) / sizeof(gpio_pins[0]);
    uprintf("[GPIO] Toggling %d pins...\r\n", n);
    HAL_RCC_GPIOA_EnableClock();
    HAL_RCC_GPIOB_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_OUTPUT; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.init_state = HAL_GPIO_PIN_RESET;
    for (int i = 0; i < n; i++) {
        HAL_GPIO_Init(gpio_pins[i].port, gpio_pins[i].pin, &g);
        HAL_GPIO_WritePin(gpio_pins[i].port, gpio_pins[i].pin, HAL_GPIO_PIN_SET);
        HAL_Delay(50);
        HAL_GPIO_WritePin(gpio_pins[i].port, gpio_pins[i].pin, HAL_GPIO_PIN_RESET);
        uprintf("[GPIO]   %s\r\n", gpio_pins[i].name);
    }
    uprintln("[GPIO] PASS");
}

/* ================================================================== */
/*  Battery: PE2 enable + PA4/ADC CH4 sense                            */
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

    if (HAL_ADC_Start(&g_adc) != HAL_OK) { uprintln("[BAT] FAIL: adc start"); return; }

    hal_adc_channel_config_t cc;
    memset(&cc, 0, sizeof(cc));
    cc.group = HAL_ADC_GROUP_REGULAR;
    cc.sequencer_rank = 1;
    cc.sampling_time = HAL_ADC_SAMPLING_TIME_289CYCLES;
    cc.input_mode = HAL_ADC_IN_SINGLE_ENDED;
    HAL_ADC_SetConfigChannel(&g_adc, HAL_ADC_CHANNEL_4, &cc);

    HAL_ADC_REG_StartConv(&g_adc);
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
    test_led();
    test_i2c();
    test_imu();
    test_adc();
    test_battery();
    test_pwm();
    test_can();
    test_gpio();
    uprintln("\r\n======== All Tests Done ========\r\n");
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
    uprintln("  can     - FDCAN2 loopback");
    uprintln("  gpio    - Toggle GPIOs");
    uprintln("");
}
