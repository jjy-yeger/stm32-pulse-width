/**
 * @file    init.h
 * @brief   Prototypes of the initialization functions and the pin map.
 *
 * Course design, variant 7: pulse width meter (STM32F429ZI, Nucleo-144).
 *
 *   PA5  (D13) - TIM2_CH1, PWM source of the measured signal
 *   PB8  (D15) - TIM4_CH3, input capture
 *   PC3  (A2)  - ADC1 channel 13, potentiometer (indication scale)
 *   PC13       - on-board button B1, positive / negative pulse
 *   LED1..LED6 - LED bar of the measurement result
 */

#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"
#include "stm32f429xx.h"

/* ---- Initialization functions (defined in init.c) ---- */
void RCC_Ini(void);
void GPIO_Ini(void);
void EXTI_ITR_Ini(void);
void SysTick_Init(void);
void PWM_Init(void);
void IC_Init(void);
void ADC_Init(void);
uint16_t ADC_Read(void);

/* ---- Pin map -------------------------------------------------------------
 * LED bar, the same six pins as in lab 2:
 *   LED1 = PB0   on-board LD1 green
 *   LED2 = PB7   on-board LD2 blue
 *   LED3 = PB14  on-board LD3 red
 *   LED4 = PC0   external, silkscreen A1
 *   LED5 = PF3   external, silkscreen A3
 *   LED6 = PF5   external, silkscreen A4
 *
 * Button:
 *   BTN1 = PC13  on-board B1, pull-down, pressed = HIGH
 *                -> EXTI line 13, vector EXTI15_10
 * ------------------------------------------------------------------------- */

/* LED pin masks inside GPIOB: LED1 (PB0), LED2 (PB7), LED3 (PB14) */
#define LED_B_PINS   ((1UL << 0) | (1UL << 7) | (1UL << 14))

/* LED pin mask inside GPIOC: LED4 (PC0) */
#define LED_C_PINS   (1UL << 0)

/* LED pin mask inside GPIOF: LED5 (PF3), LED6 (PF5) */
#define LED_F_PINS   ((1UL << 3) | (1UL << 5))

/* Button pin mask inside GPIOC: BTN1 (PC13) */
#define BTN1_PIN     (1UL << 13)

/* ---- Timer constants -----------------------------------------------------
 * APB1 = 45 MHz, the timer clock is twice APB1, so TIM3 and TIM4 count at
 * 90 MHz.
 *
 * TIM2: 90 MHz / 180 = 500 kHz, 2 us per count,
 *       50000 counts = 100 ms period, CCR1 = 39999 -> 80 ms high, 20 ms low.
 *
 * TIM4: 90 MHz / 90 = 1 MHz, 1 us per count. The counter is 16 bit and
 *       overflows every 65536 us = 65.5 ms, so the 80 ms pulse needs the
 *       overflow counter, this is the overflow processing of the task.
 * ------------------------------------------------------------------------- */
#define TIM2_PSC     179U
#define TIM2_ARR     49999U
#define TIM2_CCR1    39999U

#define TIM4_PSC     89U
#define TIM4_ARR     0xFFFFU

#endif /* INIT_H */
