/**
 * @file    board.c
 * @brief   XIAO-C5 board peripheral initialization.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#include "board.h"

/* --- Global peripheral handles --- */
hal_uart_handle_t  g_uart;
hal_i2c_handle_t   g_i2c2;
hal_adc_handle_t   g_adc;
hal_tim_handle_t   g_tim;
hal_fdcan_handle_t g_fdcan;

/* ================================================================== */
/*  System clock: HSE 48 MHz -> PSI 144 MHz -> PSIS                  */
/* ================================================================== */
void board_clock_init(void)
{
    if (HAL_RCC_HSE_Enable(HAL_RCC_HSE_ON) != HAL_OK) Error_Handler();

    hal_rcc_psi_config_t psi;
    psi.psi_source = HAL_RCC_PSI_SRC_HSE;
    psi.psi_ref    = HAL_RCC_PSI_REF_48MHZ;
    psi.psi_out    = HAL_RCC_PSI_OUT_144MHZ;
    if (HAL_RCC_PSI_SetConfig(&psi) != HAL_OK) Error_Handler();
    if (HAL_RCC_PSIS_Enable() != HAL_OK) Error_Handler();

    HAL_FLASH_ITF_SetLatency(HAL_FLASH, HAL_FLASH_ITF_LATENCY_4);
    if (HAL_RCC_SetSYSCLKSource(HAL_RCC_SYSCLK_SRC_PSIS) != HAL_OK) Error_Handler();
    HAL_FLASH_ITF_SetProgrammingDelay(HAL_FLASH, HAL_FLASH_ITF_PROGRAM_DELAY_2);

    hal_rcc_bus_clk_config_t bus;
    bus.hclk_prescaler  = HAL_RCC_HCLK_PRESCALER1;
    bus.pclk1_prescaler = HAL_RCC_PCLK_PRESCALER1;
    bus.pclk2_prescaler = HAL_RCC_PCLK_PRESCALER1;
    bus.pclk3_prescaler = HAL_RCC_PCLK_PRESCALER1;
    if (HAL_RCC_SetBusClockConfig(&bus) != HAL_OK) Error_Handler();
    if (HAL_UpdateCoreClock() != HAL_OK) Error_Handler();
}

/* ================================================================== */
/*  USART1: PA9 TX=AF7, PA10 RX=AF7, 115200 8N1                      */
/* ================================================================== */
void board_uart_init(void)
{
    if (HAL_UART_Init(&g_uart, HAL_UART1) != HAL_OK) Error_Handler();
    HAL_RCC_USART1_EnableClock();
    HAL_RCC_USART1_SetKernelClkSource(HAL_RCC_USART1_CLK_SRC_PCLK2);

    HAL_RCC_GPIOA_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_ALTERNATE; g.speed = HAL_GPIO_SPEED_FREQ_HIGH;
    g.pull = HAL_GPIO_PULL_UP; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.alternate = HAL_GPIO_AF_7; g.init_state = HAL_GPIO_PIN_RESET;
    HAL_GPIO_Init(HAL_GPIOA, HAL_GPIO_PIN_9, &g);
    HAL_GPIO_Init(HAL_GPIOA, HAL_GPIO_PIN_10, &g);

    hal_uart_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.baud_rate = 115200; cfg.clock_prescaler = HAL_UART_PRESCALER_DIV1;
    cfg.word_length = HAL_UART_WORD_LENGTH_8_BIT; cfg.stop_bits = HAL_UART_STOP_BIT_1;
    cfg.parity = HAL_UART_PARITY_NONE; cfg.direction = HAL_UART_DIRECTION_TX_RX;
    cfg.hw_flow_ctl = HAL_UART_HW_CONTROL_NONE; cfg.oversampling = HAL_UART_OVERSAMPLING_16;
    cfg.one_bit_sampling = HAL_UART_ONE_BIT_SAMPLE_DISABLE;
    if (HAL_UART_SetConfig(&g_uart, &cfg) != HAL_OK) Error_Handler();
}

/* ================================================================== */
/*  LED: PB12 (active-low)                                            */
/* ================================================================== */
void board_led_init(void)
{
    HAL_RCC_GPIOB_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_OUTPUT; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.init_state = HAL_GPIO_PIN_SET;
    HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_12, &g);
}

/* ================================================================== */
/*  I2C2: PB3 SCL=AF9, PB4 SDA=AF9, 100 kHz (onboard IMU bus)        */
/* ================================================================== */
void board_i2c_init(void)
{
    /* I2C2 */
    if (HAL_I2C_Init(&g_i2c2, HAL_I2C2) != HAL_OK) Error_Handler();
    HAL_RCC_I2C2_EnableClock();
    HAL_RCC_I2C2_SetKernelClkSource(HAL_RCC_I2C2_CLK_SRC_PCLK1);

    hal_i2c_config_t i2c_cfg;
    memset(&i2c_cfg, 0, sizeof(i2c_cfg));
    i2c_cfg.timing = LL_I2C_CONVERT_TIMINGS(7, 3, 3, 72, 85);
    i2c_cfg.own_address1 = 0;
    i2c_cfg.addressing_mode = HAL_I2C_ADDRESSING_7BIT;
    if (HAL_I2C_SetConfig(&g_i2c2, &i2c_cfg) != HAL_OK) Error_Handler();
    HAL_I2C_EnableAnalogFilter(&g_i2c2);

    HAL_RCC_GPIOB_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_ALTERNATE; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.pull = HAL_GPIO_PULL_UP; g.output_type = HAL_GPIO_OUTPUT_OPENDRAIN;
    g.alternate = HAL_GPIO_AF_9; g.init_state = HAL_GPIO_PIN_RESET;
    HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_3, &g);
    HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_4, &g);
}

/* ================================================================== */
/*  ADC1: PA0–PA4 analog, 12-bit                                     */
/* ================================================================== */
void board_adc_init(void)
{
    if (HAL_ADC_Init(&g_adc, HAL_ADC1) != HAL_OK) Error_Handler();
    HAL_RCC_ADC12_EnableClock();
    HAL_RCC_ADCDAC_SetKernelClkSource(HAL_RCC_ADCDAC_CLK_SRC_PSIS);

    hal_adc_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.resolution = HAL_ADC_RESOLUTION_12_BIT;
    cfg.sampling_mode = HAL_ADC_SAMPLING_MODE_NORMAL;
    if (HAL_ADC_SetConfig(&g_adc, &cfg) != HAL_OK) Error_Handler();

    hal_adc_reg_config_t reg;
    memset(&reg, 0, sizeof(reg));
    reg.trigger_src = HAL_ADC_REG_TRIG_SOFTWARE;
    reg.trigger_edge = HAL_ADC_REG_TRIG_EDGE_NONE;
    reg.sequencer_length = 1;
    reg.sequencer_discont = HAL_ADC_REG_SEQ_DISCONT_DISABLE;
    reg.continuous = HAL_ADC_REG_CONV_SINGLE;
    reg.overrun = HAL_ADC_REG_OVR_DATA_OVERWRITTEN;
    if (HAL_ADC_REG_SetConfig(&g_adc, &reg) != HAL_OK) Error_Handler();

    HAL_RCC_GPIOA_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_ANALOG; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.init_state = HAL_GPIO_PIN_RESET;
    for (int i = 0; i <= 4; i++)
        HAL_GPIO_Init(HAL_GPIOA, (uint32_t)(1UL << i), &g);

    /* Note: HAL_ADC_Calibrate() is called in test_adc() after HAL_ADC_Start(),
       per STM32C5 HAL 2.0 state machine requirements. */
}

/* ================================================================== */
/*  TIM1 CH1 PWM: PA8=AF1, 1kHz 50%                                  */
/* ================================================================== */
void board_tim_init(void)
{
    if (HAL_TIM_Init(&g_tim, HAL_TIM1) != HAL_OK) Error_Handler();
    HAL_RCC_TIM1_EnableClock();

    hal_tim_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.prescaler = 143; cfg.counter_mode = HAL_TIM_COUNTER_UP;
    cfg.period = 999; cfg.repetition_counter = 0;
    cfg.clock_sel.clock_source = HAL_TIM_CLK_INTERNAL;
    if (HAL_TIM_SetConfig(&g_tim, &cfg) != HAL_OK) Error_Handler();

    hal_tim_oc_compare_unit_config_t oc;
    memset(&oc, 0, sizeof(oc));
    oc.mode = HAL_TIM_OC_PWM1; oc.pulse = 500;
    HAL_TIM_OC_SetConfigCompareUnit(&g_tim, HAL_TIM_OC_COMPARE_UNIT_1, &oc);

    hal_tim_oc_channel_config_t ch;
    memset(&ch, 0, sizeof(ch));
    ch.polarity = HAL_TIM_OC_HIGH;
    HAL_TIM_OC_SetConfigChannel(&g_tim, HAL_TIM_CHANNEL_1, &ch);

    HAL_RCC_GPIOA_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_ALTERNATE; g.speed = HAL_GPIO_SPEED_FREQ_HIGH;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.alternate = HAL_GPIO_AF_1; g.init_state = HAL_GPIO_PIN_RESET;
    HAL_GPIO_Init(HAL_GPIOA, HAL_GPIO_PIN_8, &g);
}

/* ================================================================== */
/*  FDCAN2: PB13 TX=AF9, PB5 RX=AF9, transceiver STB=PB14 (low=active)*/
/*  Boots in INTERNAL_LOOPBACK for the one-board `can` self-test;    */
/*  two-board tests (can_master/can_slave) switch to NORMAL at runtime. */
/* ================================================================== */
static hal_status_t fdcan_apply_mode(hal_fdcan_mode_t mode)
{
    hal_fdcan_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.nominal_bit_timing.nominal_prescaler = 18;
    cfg.nominal_bit_timing.nominal_time_seg1 = 13;
    cfg.nominal_bit_timing.nominal_time_seg2 = 2;
    cfg.nominal_bit_timing.nominal_jump_width = 2;
    cfg.data_bit_timing.data_prescaler = 18;
    cfg.data_bit_timing.data_time_seg1 = 5;
    cfg.data_bit_timing.data_time_seg2 = 1;
    cfg.data_bit_timing.data_jump_width = 1;
    cfg.mode = mode;
    cfg.frame_format = HAL_FDCAN_FRAME_FORMAT_CLASSIC_CAN;
    cfg.auto_retransmission = HAL_FDCAN_AUTO_RETRANSMISSION_DISABLE;
    cfg.transmit_pause = HAL_FDCAN_TRANSMIT_PAUSE_DISABLE;
    cfg.protocol_exception = HAL_FDCAN_PROTOCOL_EXCEPTION_DISABLE;
    cfg.std_filters_nbr = 0; cfg.ext_filters_nbr = 0;
    cfg.tx_fifo_queue_mode = HAL_FDCAN_TX_MODE_FIFO;
    if (HAL_FDCAN_SetConfig(&g_fdcan, &cfg) != HAL_OK) return HAL_ERROR;
    HAL_FDCAN_SetClockDivider(&g_fdcan, HAL_FDCAN_CLOCK_DIV_1);
    return HAL_OK;
}

/* Configure the FDCAN2 GPIOs: PB5 RX / PB13 TX = AF9, PB14 transceiver
   standby = output low (active). Factored out so board_fdcan_set_mode()
   can re-apply it — test_gpio() may have reconfigured these header pins
   as plain GPIO outputs, which would leave two-board CAN without a
   physical RX/TX path. GPIO writes are independent of the message-RAM
   layout, so re-applying them is safe. */
static void fdcan_config_gpio(void)
{
    HAL_RCC_GPIOB_EnableClock();
    hal_gpio_config_t g;
    g.mode = HAL_GPIO_MODE_ALTERNATE; g.speed = HAL_GPIO_SPEED_FREQ_HIGH;
    g.pull = HAL_GPIO_PULL_NO; g.output_type = HAL_GPIO_OUTPUT_PUSHPULL;
    g.alternate = HAL_GPIO_AF_9; g.init_state = HAL_GPIO_PIN_RESET;
    HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_5, &g);
    HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_13, &g);

    /* Transceiver standby: PB14 low = normal (active) */
    g.mode = HAL_GPIO_MODE_OUTPUT; g.speed = HAL_GPIO_SPEED_FREQ_LOW;
    g.init_state = HAL_GPIO_PIN_RESET;
    HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_14, &g);
}

void board_fdcan_init(void)
{
    HAL_RCC_FDCAN_EnableClock();
    HAL_RCC_FDCAN_SetKernelClkSource(HAL_RCC_FDCAN_CLK_SRC_PSIS);

    if (HAL_FDCAN_Init(&g_fdcan, HAL_FDCAN2) != HAL_OK) Error_Handler();
    if (fdcan_apply_mode(HAL_FDCAN_MODE_INTERNAL_LOOPBACK) != HAL_OK) Error_Handler();

    fdcan_config_gpio();
}

/* Switch FDCAN2 operating mode at runtime by re-applying the config.
   HAL_FDCAN_SetConfig enters init mode and reprograms mode / bit timing
   / TX-FIFO-mode while PRESERVING the message-RAM layout (TXBC.TFQS, TBSA,
   RXF0C, ...), so the TX/RX FIFOs stay usable.
   Do NOT use HAL_FDCAN_DeInit here — it resets the message RAM and the TX
   FIFO comes back reported as full, making HAL_FDCAN_ReqTransmitMsgFromFIFOQ
   fail immediately ("FAIL: TX"). Only call this when the peripheral is not
   started; the two-board tests Stop first.
   The GPIO AF config (PB5/PB13) is re-applied here too: test_gpio() may have
   repurposed those header pins as GPIO outputs, which would break two-board
   CAN. GPIO writes are independent of the message-RAM layout. */
hal_status_t board_fdcan_set_mode(hal_fdcan_mode_t mode)
{
    HAL_RCC_FDCAN_EnableClock();   /* idempotent; clock stays on after boot */
    hal_status_t s = fdcan_apply_mode(mode);
    fdcan_config_gpio();           /* restore AF9 on PB5/PB13 after test_gpio() */
    return s;
}
