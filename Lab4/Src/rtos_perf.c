#include "rtos_perf.h"
#include "stm32c0xx_hal.h"

/* TIM14 runs at 1 MHz and extends its 16-bit hardware count to 32 bits.
 * It is deliberately separate from TIM3, which generates servo PWM. */
static volatile uint32_t s_tim14_high;

void rtos_perf_init(void)
{
    __HAL_RCC_TIM14_CLK_ENABLE();
    TIM14->CR1 = 0U;
    TIM14->DIER = 0U;
    TIM14->PSC = (SystemCoreClock / 1000000U) - 1U;
    TIM14->ARR = 0xFFFFU;
    TIM14->EGR = TIM_EGR_UG;
    TIM14->SR = 0U;
    TIM14->CNT = 0U;
    s_tim14_high = 0U;
    NVIC_SetPriority(TIM14_IRQn, 2U);
    NVIC_EnableIRQ(TIM14_IRQn);
    TIM14->DIER = TIM_DIER_UIE;
    TIM14->CR1 = TIM_CR1_CEN;
}

void rtos_perf_irq_handler(void)
{
    if ((TIM14->SR & TIM_SR_UIF) != 0U)
    {
        TIM14->SR = (uint32_t)~TIM_SR_UIF;
        s_tim14_high += 0x10000UL;
    }
}

uint32_t rtos_perf_now_us(void)
{
    uint32_t saved = __get_PRIMASK();
    __disable_irq();
    uint32_t high = s_tim14_high;
    uint32_t low = (uint32_t)(TIM14->CNT & 0xFFFFU);
    /* Account for a wrap whose IRQ is still pending. */
    if ((TIM14->SR & TIM_SR_UIF) != 0U)
    {
        high += 0x10000UL;
        low = (uint32_t)(TIM14->CNT & 0xFFFFU);
    }
    if (saved == 0U)
    {
        __enable_irq();
    }
    return high + low;
}
