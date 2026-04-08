#ifndef METRICS_H
#define METRICS_H

#include "project_types.h"

typedef struct {
    uint64_t uart_bytes;
    uint64_t can_frames;
    uint64_t spi_bytes;
    uint64_t i2c_transactions;
    uint32_t error_count;
    uint32_t recovery_count;
    uint32_t deadline_miss_count;
    uint32_t max_uart_queue_depth;
    uint32_t max_can_queue_depth;
    double max_task_jitter_ms;
    double jitter_samples[128];
    size_t jitter_sample_count;
} runtime_metrics_t;

void metrics_reset(runtime_metrics_t *metrics);
void metrics_push_jitter(runtime_metrics_t *metrics, double jitter_ms);
double metrics_percentile95(const runtime_metrics_t *metrics);

#endif
