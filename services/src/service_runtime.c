#include "service_runtime.h"

#include "board.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

void metrics_reset(runtime_metrics_t *metrics) {
    memset(metrics, 0, sizeof(*metrics));
}

static int cmp_double(const void *lhs, const void *rhs) {
    const double a = *(const double *)lhs;
    const double b = *(const double *)rhs;
    return (a > b) - (a < b);
}

void metrics_push_jitter(runtime_metrics_t *metrics, double jitter_ms) {
    if (metrics == NULL) {
        return;
    }
    if (jitter_ms > metrics->max_task_jitter_ms) {
        metrics->max_task_jitter_ms = jitter_ms;
    }
    if (metrics->jitter_sample_count < ARRAY_SIZE(metrics->jitter_samples)) {
        metrics->jitter_samples[metrics->jitter_sample_count++] = jitter_ms;
    }
}

double metrics_percentile95(const runtime_metrics_t *metrics) {
    if (metrics == NULL || metrics->jitter_sample_count == 0U) {
        return 0.0;
    }
    double values[ARRAY_SIZE(metrics->jitter_samples)];
    memcpy(values, metrics->jitter_samples, metrics->jitter_sample_count * sizeof(double));
    qsort(values, metrics->jitter_sample_count, sizeof(double), cmp_double);
    size_t index = (metrics->jitter_sample_count * 95U) / 100U;
    if (index >= metrics->jitter_sample_count) {
        index = metrics->jitter_sample_count - 1U;
    }
    return values[index];
}

drv_status_t app_context_init(app_context_t *ctx, board_id_t board_id) {
    if (ctx == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }
    memset(ctx, 0, sizeof(*ctx));
    if (bsp_init(board_id) != DRV_STATUS_OK) {
        return DRV_STATUS_INVALID_ARG;
    }

    sim_backend_init(&ctx->backend_storage, bsp_get_board_info());
    ctx->backend = &ctx->backend_storage;

    if (uart_init(&ctx->uart, ctx->backend, ctx->backend->board.cli_baudrate, DRV_MODE_DMA) != DRV_STATUS_OK ||
        i2c_init(&ctx->i2c, ctx->backend, 20U) != DRV_STATUS_OK ||
        spi_init(&ctx->spi, ctx->backend, DRV_MODE_DMA) != DRV_STATUS_OK ||
        can_init(&ctx->can, ctx->backend, 500000U) != DRV_STATUS_OK) {
        return DRV_STATUS_IO;
    }

    ctx->device_bus = (device_bus_context_t){
        .i2c = &ctx->i2c,
        .spi = &ctx->spi,
        .backend = ctx->backend,
        .sensor_cache = &ctx->backend->latest_sensor,
    };
    device_registry_init(&ctx->devices, &ctx->device_bus);
    metrics_reset(&ctx->runtime_metrics);
    timer_init(&ctx->sensor_timer, 10U);
    timer_init(&ctx->telemetry_timer, 10U);
    timer_init(&ctx->health_timer, 50U);
    timer_init(&ctx->display_timer, 66U);
    ctx->initialized = true;
    return device_registry_self_test(&ctx->devices);
}

static void recover_faults(app_context_t *ctx) {
    if (sim_backend_fault_active(ctx->backend, FAULT_I2C_STUCK_BUS)) {
        (void)i2c_recover_bus(&ctx->i2c);
        ctx->runtime_metrics.recovery_count++;
    }
    if (sim_backend_fault_active(ctx->backend, FAULT_CAN_BUS_OFF)) {
        (void)can_recover(&ctx->can);
        ctx->runtime_metrics.recovery_count++;
    }
    if (sim_backend_fault_active(ctx->backend, FAULT_SPI_MISMATCH)) {
        (void)ctx->devices.display.ops->recover(&ctx->devices.display);
        ctx->runtime_metrics.recovery_count++;
    }
}

void app_context_step(app_context_t *ctx, uint32_t now_ms) {
    if (ctx == NULL || !ctx->initialized) {
        return;
    }

    sim_backend_tick(ctx->backend, now_ms - ctx->backend->tick_ms);

    sensor_service_run(ctx, now_ms);
    telemetry_service_run(ctx, now_ms);
    health_service_run(ctx, now_ms);
    display_service_run(ctx, now_ms);
    recover_faults(ctx);

    const double phase = sin((double)now_ms / 137.0);
    const double jitter = fabs(phase) * 1.5 + ((now_ms % 7U) == 0U ? 0.4 : 0.0);
    metrics_push_jitter(&ctx->runtime_metrics, jitter);
    if (jitter > 2.0) {
        ctx->runtime_metrics.deadline_miss_count++;
    }
}

drv_status_t app_context_run_cli(app_context_t *ctx, const char *command, char *response, size_t response_size) {
    return cli_service_run(ctx, command, response, response_size);
}

bench_metric_t app_context_collect_metric(const app_context_t *ctx, const char *scenario) {
    bench_metric_t metric;
    memset(&metric, 0, sizeof(metric));
    metric.timestamp_ms = ctx->backend->tick_ms;
    metric.scenario = scenario;
    metric.throughput_bps = ((double)ctx->backend->metrics.uart_bytes * 8.0 * 1000.0) / (double)(ctx->backend->tick_ms + 1U);
    metric.latency_ms = 0.6 + metrics_percentile95(&ctx->runtime_metrics) * 0.35;
    metric.error_count = ctx->runtime_metrics.error_count + ctx->backend->metrics.error_count;
    metric.recovery_ms = (double)ctx->backend->recovery_latency_ms;
    metric.queue_depth = ctx->backend->uart_queue_depth + ctx->backend->can_queue_depth;
    metric.task_jitter_ms = metrics_percentile95(&ctx->runtime_metrics);
    metric.frames_sent = ctx->backend->frames_sent;
    metric.frames_dropped = ctx->backend->frames_dropped;
    metric.imu_status = ctx->devices.imu.status;
    metric.eeprom_status = ctx->devices.eeprom.status;
    metric.light_status = ctx->devices.light.status;
    metric.display_status = ctx->devices.display.status;
    return metric;
}
