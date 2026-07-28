/**
 * @file    stm32_external_env.h
 * @brief   Board-specific external oscillator values for XIAO-C5.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#ifndef STM32_EXTERNAL_ENV_H
#define STM32_EXTERNAL_ENV_H

/* XIAO-C5: 48 MHz external crystal (confirmed from Seeed device tree) */
#if !defined(HSE_VALUE)
#define HSE_VALUE    48000000UL
#endif

#if !defined(HSE_STARTUP_TIMEOUT)
#define HSE_STARTUP_TIMEOUT  100UL  /* ms */
#endif

/* LSE: 32.768 kHz crystal on board */
#if !defined(LSE_VALUE)
#define LSE_VALUE    32768UL
#endif

#if !defined(LSE_STARTUP_TIMEOUT)
#define LSE_STARTUP_TIMEOUT  5000UL  /* ms — conservative for 32.768 kHz crystal */
#endif

#endif /* STM32_EXTERNAL_ENV_H */
