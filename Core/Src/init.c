/**
 * @file    init.c
 * @brief   Initialization: RCC 180 MHz, GPIO, EXTI, SysTick, PWM, capture, ADC.
 *
 * Course design, variant 7: pulse width meter (STM32F429ZI, Nucleo-144).
 * RCC_Ini and SysTick_Init are taken from the lab guide, appendix A.
 * PWM_Init, IC_Init and ADC_Init follow the timer and ADC sections of the
 * course design guide.
 */

#include "init.h"

/**
 * @brief Clock system: HSE -> PLL -> SYSCLK = 180 MHz, APB1 = 45 MHz.
 */
void RCC_Ini(void)
{
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    CLEAR_REG(RCC->CFGR);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk,
               RCC_PLLCFGR_PLLN_2 | RCC_PLLCFGR_PLLN_4 |
               RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_7);
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk);

    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY));

    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);

    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
}

/**
 * @brief GPIO: 6 LEDs, button B1, PWM output PA5, capture input PB8, ADC PC3.
 */
void GPIO_Ini(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |
                          RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOFEN);

    /* LED1, LED2, LED3 on GPIOB: PB0, PB7, PB14 */
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE0_0 |
                          GPIO_MODER_MODE7_0 |
                          GPIO_MODER_MODE14_0);

    /* LED4 on GPIOC: PC0 */
    SET_BIT(GPIOC->MODER, GPIO_MODER_MODE0_0);

    /* LED5, LED6 on GPIOF: PF3, PF5 */
    SET_BIT(GPIOF->MODER, GPIO_MODER_MODE3_0 |
                          GPIO_MODER_MODE5_0);

    /* All LEDs off at startup */
    SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR0 | GPIO_BSRR_BR7 | GPIO_BSRR_BR14);
    SET_BIT(GPIOC->BSRR, GPIO_BSRR_BR0);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR3 | GPIO_BSRR_BR5);

    /* Button B1: PC13, input with pull-down */
    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODE13_Msk);
    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13_Msk, GPIO_PUPDR_PUPD13_1);

    /* Potentiometer: PC3 (A2) analog input, ADC channel 13 */
    SET_BIT(GPIOC->MODER, GPIO_MODER_MODE3_Msk);
    CLEAR_BIT(GPIOC->PUPDR, GPIO_PUPDR_PUPD3_Msk);

    /* PWM output: PA5 (D13), AF1 = TIM2_CH1 */
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODE5_Msk, GPIO_MODER_MODE5_1);
    MODIFY_REG(GPIOA->AFR[0], GPIO_AFRL_AFSEL5_Msk, GPIO_AFRL_AFSEL5_0);

    /* Capture input: PB8 (D15), AF2 = TIM4_CH3 */
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODE8_Msk, GPIO_MODER_MODE8_1);
    MODIFY_REG(GPIOB->AFR[1], GPIO_AFRH_AFSEL8_Msk, GPIO_AFRH_AFSEL8_1);
}

/**
 * @brief EXTI: button B1 on PC13, line 13, rising edge.
 */
void EXTI_ITR_Ini(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);

    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk,
               SYSCFG_EXTICR4_EXTI13_PC);
    SET_BIT(EXTI->IMR, EXTI_IMR_MR13);
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13);
    CLEAR_BIT(EXTI->FTSR, EXTI_FTSR_TR13);
    NVIC_SetPriority(EXTI15_10_IRQn,
                     NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/**
 * @brief SysTick: 1 kHz, 1 ms per tick.
 */
void SysTick_Init(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk,
               179999 << SysTick_LOAD_RELOAD_Pos);
    MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk,
               179999 << SysTick_VAL_CURRENT_Pos);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
}

/**
 * @brief PWM source of the measured signal: TIM2 channel 1 on PA5 (D13).
 *
 * Timer clock 90 MHz, PSC 179 gives 500 kHz, 2 us per count.
 * ARR 49999 gives a period of 100 ms, CCR1 39999 gives 80 ms high and
 * 20 ms low. The jumper D13 -> D15 feeds this signal to the capture input.
 */
void PWM_Init(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM2EN);

    TIM2->PSC = TIM2_PSC;
    TIM2->ARR = TIM2_ARR;
    TIM2->CCR1 = TIM2_CCR1;

    /* Channel 1: output, PWM mode 1, preload enabled */
    MODIFY_REG(TIM2->CCMR1, TIM_CCMR1_OC1M_Msk | TIM_CCMR1_CC1S_Msk,
               TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2);
    SET_BIT(TIM2->CCMR1, TIM_CCMR1_OC1PE);
    SET_BIT(TIM2->CCER, TIM_CCER_CC1E);

    SET_BIT(TIM2->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM2->EGR, TIM_EGR_UG);
    SET_BIT(TIM2->CR1, TIM_CR1_CEN);
}

/**
 * @brief Input capture: TIM4 channel 3 on PB8 (D15).
 *
 * Timer clock 90 MHz, PSC 89 gives 1 MHz, 1 us per count.
 * Both edges are captured, so the handler receives the start and the end of
 * every pulse. The counter is 16 bit and overflows every 65.5 ms, therefore
 * the overflow interrupt is also enabled.
 */
void IC_Init(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM4EN);

    TIM4->PSC = TIM4_PSC;
    TIM4->ARR = TIM4_ARR;

    /* Channel 3: input, IC3 mapped to TI3 */
    MODIFY_REG(TIM4->CCMR2, TIM_CCMR2_CC3S_Msk, TIM_CCMR2_CC3S_0);

    /* Capture on both edges */
    SET_BIT(TIM4->CCER, TIM_CCER_CC3E | TIM_CCER_CC3P | TIM_CCER_CC3NP);

    /* Interrupt on capture and on counter overflow */
    SET_BIT(TIM4->DIER, TIM_DIER_CC3IE | TIM_DIER_UIE);
    NVIC_SetPriority(TIM4_IRQn,
                     NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    NVIC_EnableIRQ(TIM4_IRQn);

    SET_BIT(TIM4->EGR, TIM_EGR_UG);
    SET_BIT(TIM4->CR1, TIM_CR1_CEN);
}

/**
 * @brief ADC1, channel 13 on PC3 (A2), single conversion, polling.
 */
void ADC_Init(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_ADC1EN);

    /* ADC clock: APB2 90 MHz / 4 = 22.5 MHz, below the 36 MHz limit */
    MODIFY_REG(ADC->CCR, ADC_CCR_ADCPRE, ADC_CCR_ADCPRE_0);

    CLEAR_REG(ADC1->CR1);                    /* 12 bit, no scan mode       */
    CLEAR_REG(ADC1->CR2);                    /* right align, single mode   */
    SET_BIT(ADC1->CR2, ADC_CR2_EOCS);

    /* Sample time 84 cycles for channel 13 */
    MODIFY_REG(ADC1->SMPR1, ADC_SMPR1_SMP13, ADC_SMPR1_SMP13_2);

    CLEAR_REG(ADC1->SQR1);                   /* sequence length 1          */
    MODIFY_REG(ADC1->SQR3, ADC_SQR3_SQ1, 13U << ADC_SQR3_SQ1_Pos);

    SET_BIT(ADC1->CR2, ADC_CR2_ADON);
}

/**
 * @brief Read the potentiometer: one conversion of channel 13, result 0..4095.
 */
uint16_t ADC_Read(void)
{
    if (READ_BIT(ADC1->SR, ADC_SR_OVR))
    {
        CLEAR_BIT(ADC1->SR, ADC_SR_OVR);
    }

    SET_BIT(ADC1->CR2, ADC_CR2_SWSTART);
    while (READ_BIT(ADC1->SR, ADC_SR_EOC) == 0) { }

    return (uint16_t)READ_REG(ADC1->DR);
}
