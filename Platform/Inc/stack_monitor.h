#ifndef STACK_MONITOR_H
#define STACK_MONITOR_H

#include <stdint.h>

/* Call once at the beginning of main(), before HAL_Init().
 * Result is a stack high-water approximation since this call.
 */
void stack_monitor_init(void);
uint32_t stack_monitor_peak_bytes(void);
uint32_t stack_monitor_reserved_bytes(void);
uint8_t stack_monitor_overflow_detected(void);

#endif /* STACK_MONITOR_H */
