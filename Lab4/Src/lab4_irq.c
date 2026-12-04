#include "main.h"
#include "rtos_perf.h"

/* SVC_Handler and PendSV_Handler come from FreeRTOS ARM_CM0/portasm.c.
 * SysTick_Handler comes from FreeRTOS ARM_CM0/port.c via the config alias.
 * Do not compile Core/Src/stm32c0xx_it.c in the RTOS firmware. */
void NMI_Handler(void)
{
    for (;;) { }
}
void HardFault_Handler(void)
{
    __disable_irq();
    for (;;) { }
}
void TIM14_IRQHandler(void)
{
    rtos_perf_irq_handler();
}
void EXTI4_15_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(User_Button_Pin);
}
