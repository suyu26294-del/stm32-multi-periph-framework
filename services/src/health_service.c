#include "service_runtime.h"

drv_status_t health_service_run(app_context_t *ctx, uint32_t now_ms) {
    if (!timer_expired(&ctx->health_timer, now_ms)) {
        return DRV_STATUS_OK;
    }

    ctx->backend->latest_health.uptime_ms = now_ms;
    ctx->backend->latest_health.error_count = ctx->runtime_metrics.error_count + ctx->backend->metrics.error_count;
    ctx->backend->latest_health.recovery_count = ctx->runtime_metrics.recovery_count + ctx->backend->metrics.recovery_count;
    ctx->backend->latest_health.uart_queue_depth = (uint32_t)uart_queue_depth(&ctx->uart);
    ctx->backend->latest_health.can_queue_depth = ctx->backend->can_queue_depth;
    ctx->backend->latest_health.jitter_p95_ms = metrics_percentile95(&ctx->runtime_metrics);
    return DRV_STATUS_OK;
}
