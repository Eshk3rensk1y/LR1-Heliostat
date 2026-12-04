#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "stm32c0xx.h"
#include "rtos_perf.h"

/* STM32C031C6 / Cortex-M0+, 48 MHz, 12 KiB SRAM. */
#define configUSE_PREEMPTION                       1
#define configUSE_TIME_SLICING                     1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION    0
#define configCPU_CLOCK_HZ                         ( SystemCoreClock )
#ifndef LAB4_TICK_RATE_HZ
#define LAB4_TICK_RATE_HZ 1000U
#endif
#define configTICK_RATE_HZ                         ( ( TickType_t ) LAB4_TICK_RATE_HZ )
#define configMAX_PRIORITIES                       5
#define configMINIMAL_STACK_SIZE                   128
#define configMAX_TASK_NAME_LEN                    14
#ifndef LAB4_HEAP_BYTES
#define LAB4_HEAP_BYTES 7168U
#endif
#define configTOTAL_HEAP_SIZE                      ( ( size_t ) LAB4_HEAP_BYTES )
#define configUSE_16_BIT_TICKS                     0
#define configIDLE_SHOULD_YIELD                    1
#define configUSE_MUTEXES                          1
#define configUSE_RECURSIVE_MUTEXES                0
#define configUSE_COUNTING_SEMAPHORES              0
#define configUSE_TASK_NOTIFICATIONS               1
#define configQUEUE_REGISTRY_SIZE                  0
#define configUSE_TIMERS                           0
#define configUSE_IDLE_HOOK                        0
#define configUSE_TICK_HOOK                        1
#define configCHECK_FOR_STACK_OVERFLOW             2
#define configUSE_MALLOC_FAILED_HOOK               1
#define configSUPPORT_DYNAMIC_ALLOCATION           1
#define configSUPPORT_STATIC_ALLOCATION            0
#define configUSE_TRACE_FACILITY                   1
#define configGENERATE_RUN_TIME_STATS              1
#define configUSE_STATS_FORMATTING_FUNCTIONS       0
#define configENABLE_MPU                           0
#define configKERNEL_INTERRUPT_PRIORITY             3
#define configMAX_SYSCALL_INTERRUPT_PRIORITY        0
#define configUSE_NEWLIB_REENTRANT                 0

#define INCLUDE_vTaskDelay                         1
#define INCLUDE_vTaskDelayUntil                    1
#define INCLUDE_uxTaskGetStackHighWaterMark        1
#define INCLUDE_vTaskSuspend                       1
#define INCLUDE_xTaskGetSchedulerState             1
#define INCLUDE_xTaskGetCurrentTaskHandle          1
#define INCLUDE_xTaskGetIdleTaskHandle             0
#define INCLUDE_xTaskAbortDelay                    0
#define INCLUDE_eTaskGetState                      0
#define INCLUDE_xTaskGetHandle                     0

/* The 1 MHz TIM14 counter is initialized in main before the scheduler. */
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()   do { } while (0)
#define portGET_RUN_TIME_COUNTER_VALUE()           rtos_perf_now_us()

/* Cortex-M0+ GCC FreeRTOS port provides the vector symbols directly
 * in portable/GCC/ARM_CM0/portasm.c (SVC, PendSV) and port.c (SysTick). */
#define xPortSysTickHandler                        SysTick_Handler

/* Fail visibly in the debugger; never call a blocking UART driver here. */
#define configASSERT(x) do { if (!(x)) { __disable_irq(); for (;;) { __BKPT(0); } } } while (0)

#endif
