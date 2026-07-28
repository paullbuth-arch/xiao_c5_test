/**
 * @file    stm32c5xx_it.c
 * @brief   Interrupt handlers for XIAO-C5 bare-metal project.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */

#include "stm32c5xx_hal.h"
#include "board.h"   /* fatal_blink() */

/* ------------------------------------------------------------------ */
/*  Cortex-M33 system handlers                                        */
/*  Fault handlers halt with a fast LED blink (see fatal_blink()) so  */
/*  a stuck board is visible without a debugger attached.             */
/* ------------------------------------------------------------------ */

void NMI_Handler(void)        { fatal_blink(); }
void HardFault_Handler(void)  { fatal_blink(); }
void MemManage_Handler(void)  { fatal_blink(); }
void BusFault_Handler(void)   { fatal_blink(); }
void UsageFault_Handler(void) { fatal_blink(); }
void SecureFault_Handler(void){ fatal_blink(); }
void SVC_Handler(void)        { }
void DebugMon_Handler(void)   { }
void PendSV_Handler(void)     { }

void SysTick_Handler(void)
{
    HAL_IncTick();
}
