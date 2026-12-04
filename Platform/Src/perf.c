
#include "perf.h"
#include "stm32c0xx_hal.h"

void perf_init(void)
{
    __HAL_RCC_TIM14_CLK_ENABLE();

    TIM14->CR1 = 0;
    TIM14->PSC = (SystemCoreClock / 1000000U) - 1U;
    TIM14->ARR = 0xFFFFU;
    TIM14->EGR = TIM_EGR_UG;
    TIM14->SR = 0;
    TIM14->CNT = 0;
    TIM14->CR1 = TIM_CR1_CEN;
}

uint16_t perf_now_us(void)
{
    return (uint16_t)TIM14->CNT;
}

uint16_t perf_elapsed_us(uint16_t start)
{
    return (uint16_t)(perf_now_us() - start);
}

void perf_stat_add(PerfStat *stat, uint16_t duration_us)
{
    if (stat == 0)
        return;

    if (stat->count == 0U || duration_us < stat->min_us)
        stat->min_us = duration_us;

    if (duration_us > stat->max_us)
        stat->max_us = duration_us;

    stat->sum_us += duration_us;
    stat->count++;
}

uint32_t perf_stat_avg_us(const PerfStat *stat)
{
    if (stat == 0 || stat->count == 0U)
        return 0U;

    return (uint32_t)(stat->sum_us / stat->count);
}
