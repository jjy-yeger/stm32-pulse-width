/**
 * @file    main.c
 * @brief   Course design, variant 7: pulse width meter (STM32F429ZI).
 *
 * TIM2 generates the measured signal: PWM on PA5 (D13), period 100 ms,
 * high time 80 ms, low time 20 ms. The jumper D13 -> D15 feeds this signal
 * to TIM4 channel 3 on PB8 (D15), which captures both edges at 1 us.
 *
 * The width of the pulse is the difference of two captures plus the timer
 * overflow counter, because the 16 bit counter wraps every 65.5 ms.
 *
 * Button B1 (PC13) switches between the positive and the negative pulse.
 * The potentiometer on PC3 (A2) sets the full scale of the indication from
 * 20 ms to 100 ms, the result is shown by the LED bar (1..6 LEDs).
 */

#include "init.h"

#define LED_COUNT   6U

/* ---- LED pins ------------------------------------------------------------ */
typedef struct {
    GPIO_TypeDef *port;
    uint32_t      bs;   /* BSRR bit that sets the pin   */
    uint32_t      br;   /* BSRR bit that resets the pin */
} LedPin_t;

static const LedPin_t LedPin[LED_COUNT] = {
    { GPIOB, GPIO_BSRR_BS0,  GPIO_BSRR_BR0  },   /* LED1 = PB0  */
    { GPIOB, GPIO_BSRR_BS7,  GPIO_BSRR_BR7  },   /* LED2 = PB7  */
    { GPIOB, GPIO_BSRR_BS14, GPIO_BSRR_BR14 },   /* LED3 = PB14 */
    { GPIOC, GPIO_BSRR_BS0,  GPIO_BSRR_BR0  },   /* LED4 = PC0  */
    { GPIOF, GPIO_BSRR_BS3,  GPIO_BSRR_BR3  },   /* LED5 = PF3  */
    { GPIOF, GPIO_BSRR_BS5,  GPIO_BSRR_BR5  }    /* LED6 = PF5  */
};

/* ---- Button debounce ----------------------------------------------------- */
#define DELAY_BUTTON_FILTER  100U

volatile uint32_t GlobalTickCount;       /* 1 ms counter, set by SysTick */
static uint16_t   ButtonTickCount;
volatile uint8_t  BtnEvent;              /* set by EXTI, cleared by main */

/* ---- Measurement state, written by TIM4_IRQHandler ----------------------- */
volatile uint32_t WidthUs = 0U;          /* measured pulse width, us     */
volatile uint8_t  Polarity = 1U;         /* 1 = positive, 0 = negative   */

static volatile uint32_t OverflowCount;  /* TIM4 counter overflows       */
static volatile uint32_t StartCapture;   /* capture value at the start   */
static volatile uint32_t StartOverflows; /* overflows at the start       */
static volatile uint8_t  PulseStarted;   /* 1 = start edge is captured   */

/* ---- Debug mirrors for MCUViewer ----------------------------------------- */
volatile uint32_t dbgWidthUs = 0U;
volatile uint8_t  dbgLevel = 0U;
volatile uint16_t dbgPot = 0U;
volatile uint8_t  dbgPolarity = 1U;

/* ---- Interrupt handlers -------------------------------------------------- */

/**
 * @brief SysTick, 1 ms: time base for the button debounce filter.
 */
void SysTick_Handler(void)
{
    GlobalTickCount++;
    if (ButtonTickCount < DELAY_BUTTON_FILTER)
    {
        ButtonTickCount++;
    }
}

/**
 * @brief Button B1 on PC13: an event is accepted only if 100 ms have passed
 *        since the previous accepted event.
 */
void EXTI15_10_IRQHandler(void)
{
    if (READ_BIT(EXTI->PR, EXTI_PR_PR13))
    {
        SET_BIT(EXTI->PR, EXTI_PR_PR13);              /* clear the flag */

        if (ButtonTickCount >= DELAY_BUTTON_FILTER)
        {
            BtnEvent = 1U;
            ButtonTickCount = 0U;
        }
    }
}

/**
 * @brief TIM4: input capture and counter overflow.
 *
 * The pin level tells which edge has just arrived: 1 = rising, 0 = falling.
 * For the positive pulse the rising edge is the start, for the negative
 * pulse the falling edge is the start.
 *
 * Width = (overflow difference) * 65536 + end capture - start capture.
 */
void TIM4_IRQHandler(void)
{
    uint16_t capture;
    uint8_t  rising;

    if (READ_BIT(TIM4->SR, TIM_SR_UIF))
    {
        CLEAR_BIT(TIM4->SR, TIM_SR_UIF);
        OverflowCount++;
    }

    if (READ_BIT(TIM4->SR, TIM_SR_CC3IF))
    {
        capture = (uint16_t)READ_REG(TIM4->CCR3);
        CLEAR_BIT(TIM4->SR, TIM_SR_CC3IF);

        rising = ((GPIOB->IDR & (1UL << 8)) != 0U) ? 1U : 0U;

        if (rising == Polarity)
        {
            /* start edge of the selected pulse */
            StartCapture = capture;
            StartOverflows = OverflowCount;
            PulseStarted = 1U;
        }
        else if (PulseStarted)
        {
            /* end edge of the selected pulse */
            WidthUs = ((OverflowCount - StartOverflows) << 16)
                      + capture - StartCapture;
            PulseStarted = 0U;
        }
    }
}

/* ---- LED bar ------------------------------------------------------------- */

static void LED_Set(uint8_t index, uint8_t on)
{
    if (index >= LED_COUNT)
    {
        return;
    }
    LedPin[index].port->BSRR = on ? LedPin[index].bs : LedPin[index].br;
}

/**
 * @brief Show the level 0..6 as a bar of LEDs.
 */
static void Show_Bar(uint32_t level)
{
    uint8_t i;

    for (i = 0U; i < LED_COUNT; i++)
    {
        LED_Set(i, (i < level) ? 1U : 0U);
    }
}

/* ---- Main algorithm ------------------------------------------------------ */

/**
 * @brief Button B1: switch the measured pulse polarity.
 */
static void Process_Button(void)
{
    if (BtnEvent)
    {
        BtnEvent = 0U;
        Polarity = (Polarity == 1U) ? 0U : 1U;
        PulseStarted = 0U;                /* drop the old capture */
    }
}

/**
 * @brief Potentiometer sets the full scale, the width is converted to a
 *        bar level 0..6 and shown on the LEDs.
 */
static void Update_Display(void)
{
    uint16_t pot;
    uint32_t full;
    uint32_t level;

    pot = ADC_Read();

    /* full scale: 20 ms (pot = 0) ... 100 ms (pot = 4095) */
    full = 20000U + ((uint32_t)pot * 80000U) / 4095U;

    level = (WidthUs * LED_COUNT) / full;
    if (level > LED_COUNT)
    {
        level = LED_COUNT;
    }

    Show_Bar(level);

    dbgPot = pot;
    dbgLevel = (uint8_t)level;
    dbgWidthUs = WidthUs;
    dbgPolarity = Polarity;
}

int main(void)
{
    RCC_Ini();           /* clock system, SYSCLK = 180 MHz      */
    GPIO_Ini();          /* LEDs, button, PWM pin, capture, ADC */
    PWM_Init();          /* TIM2_CH1 on PA5, 80 ms high         */
    IC_Init();           /* TIM4_CH3 on PB8, capture 1 us       */
    ADC_Init();          /* ADC1 channel 13, potentiometer      */
    EXTI_ITR_Ini();      /* button B1 on PC13                   */
    SysTick_Init();      /* 1 ms time base                      */

    while (1)
    {
        Process_Button();
        Update_Display();
    }
}
