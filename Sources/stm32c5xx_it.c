/**
 * @file    stm32c5xx_it.c
 * @brief   Interrupt handlers for XIAO-C5 bare-metal project.
 */

#include "stm32c5xx_hal.h"

/* ------------------------------------------------------------------ */
/*  Cortex-M33 system handlers                                        */
/* ------------------------------------------------------------------ */

void NMI_Handler(void)        { while (1); }
void HardFault_Handler(void)  { while (1); }
void MemManage_Handler(void)  { while (1); }
void BusFault_Handler(void)   { while (1); }
void UsageFault_Handler(void) { while (1); }
void SecureFault_Handler(void){ while (1); }
void SVC_Handler(void)        { }
void DebugMon_Handler(void)   { }
void PendSV_Handler(void)     { }

void SysTick_Handler(void)
{
    HAL_IncTick();
}
