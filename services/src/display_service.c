#include "service_runtime.h"

#include <stdio.h>
#include <string.h>

drv_status_t display_service_run(app_context_t *ctx, uint32_t now_ms) {
    if (!timer_expired(&ctx->display_timer, now_ms) || !ctx->backend->board.enable_oled) {
        return DRV_STATUS_OK;
    }

    char line[64];
    snprintf(line, sizeof(line), "T:%5.1fC L:%5.1flux #%u",
             ctx->backend->latest_sensor.temperature_c,
             ctx->backend->latest_sensor.lux,
             ctx->backend->latest_sensor.sample_id);
    return ctx->devices.display.ops->write(&ctx->devices.display, line, strlen(line));
}
