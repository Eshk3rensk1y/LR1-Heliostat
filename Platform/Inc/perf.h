
#ifndef PERF_H
#define PERF_H

#include <stdint.h>

typedef struct {
    uint32_t count;
    uint32_t min_us;
    uint32_t max_us;
    uint64_t sum_us;
} PerfStat;

void perf_init(void);
uint16_t perf_now_us(void);
uint16_t perf_elapsed_us(uint16_t start);

void perf_stat_add(PerfStat *stat, uint16_t duration_us);
uint32_t perf_stat_avg_us(const PerfStat *stat);

#endif
