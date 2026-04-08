#include "firmware_cli.h"

#include <assert.h>
#include <string.h>

int main(void) {
    app_context_t ctx;
    assert(app_context_init(&ctx, BOARD_REV_B) == DRV_STATUS_OK);

    for (uint32_t now = 10U; now <= 5000U; now += 10U) {
        app_context_step(&ctx, now);
    }

    bench_metric_t metric = app_context_collect_metric(&ctx, "integration");
    assert(metric.frames_sent > 100U);
    assert(metric.throughput_bps > 1000.0);
    assert(ctx.backend->oled_frame_count > 10U);

    char response[128];
    assert(app_context_run_cli(&ctx, "selftest", response, sizeof(response)) == DRV_STATUS_OK);
    assert(strstr(response, "PASS") != NULL);
    return 0;
}
