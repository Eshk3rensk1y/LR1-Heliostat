#ifndef HELIOSTAT_RTOS_PERF_H
#define HELIOSTAT_RTOS_PERF_H
#include <stdint.h>
void rtos_perf_init(void);
uint32_t rtos_perf_now_us(void);
void rtos_perf_irq_handler(void);
#endif
