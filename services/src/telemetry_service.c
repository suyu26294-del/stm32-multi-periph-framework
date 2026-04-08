#include "service_runtime.h"

#include <stdio.h>

drv_status_t telemetry_service_run(app_context_t *ctx, uint32_t now_ms) {
    if (!timer_expired(&ctx->telemetry_timer, now_ms)) {
        return DRV_STATUS_OK;
    }

    char payload[960];
    int written = snprintf(payload, sizeof(payload),
                           "{\"sample\":%u,\"ax\":%.2f,\"ay\":%.2f,\"az\":%.2f,\"temp\":%.2f,\"lux\":%.2f,\"board\":\"%s\",\"mode\":\"dma\",\"blob\":\"",
                           ctx->backend->latest_sensor.sample_id,
                           ctx->backend->latest_sensor.accel_g[0],
                           ctx->backend->latest_sensor.accel_g[1],
                           ctx->backend->latest_sensor.accel_g[2],
                           ctx->backend->latest_sensor.temperature_c,
                           ctx->backend->latest_sensor.lux,
                           ctx->backend->board.name);
    if (written < 0) {
        return DRV_STATUS_IO;
    }
    while (written < 930) {
        payload[written++] = "0123456789ABCDEF"[written & 0x0F];
    }
    payload[written++] = '"';
    payload[written++] = '}';
    payload[written] = '\0';

    drv_status_t uart_status = uart_write(&ctx->uart, (const uint8_t *)payload, (size_t)written);
    if (uart_status != DRV_STATUS_OK) {
        ctx->runtime_metrics.error_count++;
    }

    drv_status_t can_status = DRV_STATUS_OK;
    for (uint32_t burst = 0; burst < 10U; ++burst) {
        uint8_t can_payload[8] = {
            (uint8_t)(ctx->backend->latest_sensor.sample_id + burst),
            (uint8_t)(ctx->backend->latest_sensor.temperature_c * 2.0f),
            (uint8_t)(ctx->backend->latest_sensor.lux / 4.0f),
            (uint8_t)(ctx->backend->latest_sensor.accel_g[0] * 10.0f),
            (uint8_t)(ctx->backend->latest_sensor.accel_g[1] * 10.0f),
            (uint8_t)(ctx->backend->latest_sensor.accel_g[2] * 10.0f),
            (uint8_t)burst,
            0xA5,
        };
        drv_status_t current = can_send(&ctx->can, 0x321U + burst, can_payload, sizeof(can_payload));
        if (current != DRV_STATUS_OK) {
            can_status = current;
            ctx->runtime_metrics.error_count++;
            break;
        }
    }

    return (uart_status == DRV_STATUS_OK && can_status == DRV_STATUS_OK) ? DRV_STATUS_OK : DRV_STATUS_IO;
}
