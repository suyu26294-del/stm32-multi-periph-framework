#include "service_runtime.h"

drv_status_t sensor_service_run(app_context_t *ctx, uint32_t now_ms) {
    if (!timer_expired(&ctx->sensor_timer, now_ms)) {
        return DRV_STATUS_OK;
    }

    sensor_frame_t frame = ctx->backend->latest_sensor;
    if (ctx->devices.imu.ops->read(&ctx->devices.imu, &frame, sizeof(frame)) != DRV_STATUS_OK) {
        ctx->runtime_metrics.error_count++;
        return DRV_STATUS_IO;
    }
    if (ctx->devices.light.ops->read(&ctx->devices.light, &frame.lux, sizeof(frame.lux)) != DRV_STATUS_OK) {
        ctx->runtime_metrics.error_count++;
        return DRV_STATUS_IO;
    }
    frame.sample_id++;
    ctx->backend->latest_sensor = frame;
    ctx->backend->sensor_reads++;
    return DRV_STATUS_OK;
}
