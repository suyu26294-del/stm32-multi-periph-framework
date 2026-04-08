#include "device.h"

#include <string.h>

drv_status_t ssd1306_init(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    if (!ctx->backend->board.enable_oled) {
        device->status = DEVICE_WARN;
        return DRV_STATUS_UNSUPPORTED;
    }
    device->status = DEVICE_OK;
    return DRV_STATUS_OK;
}

drv_status_t ssd1306_self_test(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    if (!ctx->backend->board.enable_oled || sim_backend_fault_active(ctx->backend, FAULT_DEVICE_SELFTEST_FAIL)) {
        device->status = DEVICE_FAULT;
        return DRV_STATUS_IO;
    }
    device->status = DEVICE_OK;
    return DRV_STATUS_OK;
}

drv_status_t ssd1306_read(device_t *device, void *out, size_t out_size) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    if (out == NULL || out_size == 0U) {
        return DRV_STATUS_INVALID_ARG;
    }
    strncpy((char *)out, ctx->backend->latest_display_line, out_size - 1U);
    ((char *)out)[out_size - 1U] = '\0';
    return DRV_STATUS_OK;
}

drv_status_t ssd1306_write(device_t *device, const void *data, size_t data_size) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    uint8_t sink[64] = {0};
    spi_select(ctx->spi, true);
    drv_status_t status = spi_transfer(ctx->spi, (const uint8_t *)data, sink, data_size);
    spi_select(ctx->spi, false);
    if (status == DRV_STATUS_OK) {
        const size_t capped = data_size < sizeof(ctx->backend->latest_display_line) - 1U ? data_size : sizeof(ctx->backend->latest_display_line) - 1U;
        memcpy(ctx->backend->latest_display_line, data, capped);
        ctx->backend->latest_display_line[capped] = '\0';
        ctx->backend->oled_frame_count++;
    }
    return status;
}

drv_status_t ssd1306_recover(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    sim_backend_clear_fault(ctx->backend, FAULT_SPI_MISMATCH);
    ctx->backend->metrics.recovery_count++;
    return DRV_STATUS_RECOVERED;
}
