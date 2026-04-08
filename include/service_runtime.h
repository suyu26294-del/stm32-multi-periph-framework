#ifndef SERVICE_RUNTIME_H
#define SERVICE_RUNTIME_H

#include "can_driver.h"
#include "device_registry.h"
#include "metrics.h"
#include "timer_driver.h"
#include "uart_driver.h"

typedef struct {
    sim_backend_t backend_storage;
    sim_backend_t *backend;
    device_bus_context_t device_bus;
    device_registry_t devices;
    uart_handle_t uart;
    i2c_handle_t i2c;
    spi_handle_t spi;
    can_handle_t can;
    timer_handle_t sensor_timer;
    timer_handle_t telemetry_timer;
    timer_handle_t health_timer;
    timer_handle_t display_timer;
    runtime_metrics_t runtime_metrics;
    bool initialized;
} app_context_t;

drv_status_t app_context_init(app_context_t *ctx, board_id_t board_id);
void app_context_step(app_context_t *ctx, uint32_t now_ms);
drv_status_t app_context_run_cli(app_context_t *ctx, const char *command, char *response, size_t response_size);
bench_metric_t app_context_collect_metric(const app_context_t *ctx, const char *scenario);

drv_status_t sensor_service_run(app_context_t *ctx, uint32_t now_ms);
drv_status_t telemetry_service_run(app_context_t *ctx, uint32_t now_ms);
drv_status_t cli_service_run(app_context_t *ctx, const char *command, char *response, size_t response_size);
drv_status_t health_service_run(app_context_t *ctx, uint32_t now_ms);
drv_status_t display_service_run(app_context_t *ctx, uint32_t now_ms);

#endif
