// SPDX-License-Identifier: GPL-3.0-only
#include "stm32f1xx.h"
#include "gprmc.h"

enum {
    CPU_HZ = 72000000,
    TIMER_HZ = 10000,
    ALT_PUSH_PULL_2MHZ = 0xA,
    PPS_COUNTS = TIMER_HZ / 100,
    CAMERA_PERIOD = TIMER_HZ / 10,
    CAMERA_COUNTS = TIMER_HZ / 1000,
};

static volatile uint32_t pps_count;
static char sentence[GPRMC_BUFFER_SIZE];

static void configure_clock(void)
{
    // A4.1 has a 16 MHz crystal. HSE / 2 * 9 gives 72 MHz.
    RCC->CR &= ~RCC_CR_HSEBYP;
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY)) {}

    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_1; // Two wait states.
    RCC->CFGR = RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE_HSE_DIV2 |
                RCC_CFGR_PLLMULL9 | RCC_CFGR_PPRE1_DIV2;
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) {}

    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}
}

static void configure_uart(void)
{
    // PA9 is USART1_TX at J108.2. APB2 is 72 MHz, giving exact 9600 baud.
    USART1->BRR = CPU_HZ / 9600;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE;
    GPIOA->CRH = (GPIOA->CRH & ~GPIO_CRH_MODE9 & ~GPIO_CRH_CNF9) |
                 (ALT_PUSH_PULL_2MHZ << GPIO_CRH_MODE9_Pos);
}

static void configure_pwm(TIM_TypeDef *timer, uint16_t period, uint16_t pulse)
{
    // APB1 is 36 MHz and its timers run at twice the bus clock.
    timer->CR1 = TIM_CR1_ARPE | TIM_CR1_URS;
    timer->PSC = CPU_HZ / TIMER_HZ - 1;
    timer->ARR = period - 1;
    timer->CCR1 = pulse;
    timer->CCMR1 = TIM_CCMR1_OC1PE | TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1;
    timer->CCER = TIM_CCER_CC1E;
}

static void start_pulse_outputs(void)
{
    configure_pwm(TIM2, TIMER_HZ, PPS_COUNTS);
    configure_pwm(TIM3, CAMERA_PERIOD, CAMERA_COUNTS);

    // PB0 (TIM3_CH3) drives D120 for the first 10 ms of each camera cycle.
    TIM3->CCR3 = PPS_COUNTS;
    TIM3->CCMR2 = TIM_CCMR2_OC3PE | TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3M_1;
    TIM3->CCER |= TIM_CCER_CC3E;

    TIM2->EGR = TIM_EGR_UG;
    TIM3->EGR = TIM_EGR_UG;
    TIM2->SR = 0;

    // Keep both PWM outputs low until the first TIM2 rollover. TIM2 update
    // drives TIM3 ITR1 in reset mode, aligning camera pulses to each PPS.
    TIM2->CNT = TIM2->ARR;
    TIM3->CNT = TIM3->CCR3;
    TIM2->CR2 = TIM_CR2_MMS_1;
    TIM3->SMCR = TIM_SMCR_TS_0 | TIM_SMCR_SMS_2;

    GPIOA->CRL = (GPIOA->CRL & ~GPIO_CRL_MODE0 & ~GPIO_CRL_CNF0 &
                  ~GPIO_CRL_MODE6 & ~GPIO_CRL_CNF6) |
                 (ALT_PUSH_PULL_2MHZ << GPIO_CRL_MODE0_Pos) |
                 (ALT_PUSH_PULL_2MHZ << GPIO_CRL_MODE6_Pos);
    GPIOB->CRL = (GPIOB->CRL & ~GPIO_CRL_MODE0 & ~GPIO_CRL_CNF0) |
                 (ALT_PUSH_PULL_2MHZ << GPIO_CRL_MODE0_Pos);

    TIM2->DIER = TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM3->CR1 |= TIM_CR1_CEN;
    TIM2->CR1 |= TIM_CR1_CEN;
}

void TIM2_IRQHandler(void)
{
    TIM2->SR = 0;
    ++pps_count;
}

int main(void)
{
    // Start the relative acquisition clock at 2026-04-24 00:00:00 on each reset.
    GprmcTime time = {.year = 26, .month = 4, .day = 24};
    uint32_t sent = 0;

    configure_clock();
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN |
                    RCC_APB2ENR_USART1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN | RCC_APB1ENR_TIM3EN;
    (void)RCC->APB1ENR;
    configure_uart();
    start_pulse_outputs();

    for (;;) {
        __disable_irq();
        if (sent == pps_count) {
            __DSB();
            __WFI();
        }
        __enable_irq();

        const uint32_t ready = pps_count;
        if (sent == ready)
            continue;

        // After a debugger pause, skip stale frames rather than burst them.
        while (++sent != ready)
            gprmc_advance_one_second(&time);

        gprmc_format(sentence, &time);
        for (const char *byte = sentence; *byte; ++byte) {
            while (!(USART1->SR & USART_SR_TXE)) {}
            USART1->DR = (uint8_t)*byte;
        }
        gprmc_advance_one_second(&time);
    }
}
