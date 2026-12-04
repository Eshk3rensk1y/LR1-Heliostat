#include "stack_monitor.h"
#include "stm32c0xx_hal.h"
#include <stddef.h>
#include <stdint.h>

/* Linker-defined absolute symbols (not variables stored in RAM). */
extern uint32_t _estack;
extern uint32_t _Min_Stack_Size;
extern uint32_t _end;

#define STACK_PATTERN 0xDEADBEEFU
#define STACK_GUARD_BYTES 64U
#define HEAP_RESERVE_BYTES 512U

static uintptr_t painted_begin;
static uintptr_t painted_end;
static uint32_t initial_stack_usage;

void stack_monitor_init(void)
{
    const uint32_t irq_state = __get_PRIMASK();
    __disable_irq();

    const uintptr_t top = (uintptr_t)&_estack;
    const uintptr_t reserve = (uintptr_t)&_Min_Stack_Size;
    const uintptr_t sp = (uintptr_t)__get_MSP();
    const uintptr_t heap_safe_end = (uintptr_t)&_end + HEAP_RESERVE_BYTES;

    painted_begin = 0U;
    painted_end = 0U;
    initial_stack_usage = (sp <= top) ? (uint32_t)(top - sp) : 0U;

    if (reserve >= 256U && reserve <= 8192U && sp <= top &&
        sp >= STACK_GUARD_BYTES)
    {
        uintptr_t begin = top - reserve;
        uintptr_t end = (sp - STACK_GUARD_BYTES) & ~(uintptr_t)3U;
        begin = (begin + 3U) & ~(uintptr_t)3U;

        /* Never paint the area occupied by .data/.bss and the heap reserve,
         * or any address at/above the current stack pointer.
         */
        if (begin > heap_safe_end && end > begin && end < sp)
        {
            painted_begin = begin;
            painted_end = end;
            for (volatile uint32_t *p = (volatile uint32_t *)begin;
                 (uintptr_t)p < end; ++p)
            {
                *p = STACK_PATTERN;
            }
        }
    }

    if (irq_state == 0U)
    {
        __enable_irq();
    }
}

uint32_t stack_monitor_reserved_bytes(void)
{
    return (uint32_t)(uintptr_t)&_Min_Stack_Size;
}

uint8_t stack_monitor_overflow_detected(void)
{
    if (painted_begin == 0U)
    {
        return 0U;
    }
    return *(volatile const uint32_t *)painted_begin != STACK_PATTERN;
}

uint32_t stack_monitor_peak_bytes(void)
{
    const uintptr_t top = (uintptr_t)&_estack;
    if (painted_begin == 0U)
    {
        return initial_stack_usage;
    }

    uintptr_t ptr = painted_begin;
    while (ptr < painted_end &&
           *(volatile const uint32_t *)ptr == STACK_PATTERN)
    {
        ptr += sizeof(uint32_t);
    }

    /* The 64-byte safety margin means this is a conservative estimate.
     * The actual peak can be a little lower. Stack usage before init is
     * deliberately not included.
     */
    const uint32_t observed = (uint32_t)(top - ptr);
    return observed > initial_stack_usage ? observed : initial_stack_usage;
}
