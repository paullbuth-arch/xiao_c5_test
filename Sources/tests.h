/**
 * @file    tests.h
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Seeed Technology Co., Ltd.
 */
#ifndef TESTS_H
#define TESTS_H

void test_led(void);
void test_uart(void);
void test_i2c(void);
void test_imu(void);
void test_adc(void);
void test_pwm(void);
void test_can(void);
void test_can_master(void);
void test_can_slave(void);
void test_gpio(void);
void test_battery(void);

void run_all_tests(void);
void run_boot_selfcheck(void);
void print_help(void);

#endif
