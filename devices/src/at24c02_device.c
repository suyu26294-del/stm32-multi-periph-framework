#include "device.h"

#include <string.h>

drv_status_t at24c02_init(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    drv_status_t status = i2c_probe(ctx->i2c, device->address);
    device->status = (status == DRV_STATUS_OK) ? DEVICE_OK : DEVICE_FAULT;
    return status;
}

drv_status_t at24c02_self_test(device_t *device) {
    static const uint8_t pattern[] = { 0xC0, 0xDE, 0x42, 0x55 };
    uint8_t readback[sizeof(pattern)] = {0};
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    if (sim_backend_fault_active(ctx->backend, FAULT_DEVICE_SELFTEST_FAIL)) {
        device->status = DEVICE_FAULT;
        return DRV_STATUS_IO;
    }
    if (i2c_mem_write(ctx->i2c, device->address, 0x10, pattern, sizeof(pattern)) != DRV_STATUS_OK) {
        return DRV_STATUS_IO;
    }
    if (i2c_mem_read(ctx->i2c, device->address, 0x10, readback, sizeof(readback)) != DRV_STATUS_OK) {
        return DRV_STATUS_IO;
    }
    device->status = (memcmp(pattern, readback, sizeof(pattern)) == 0) ? DEVICE_OK : DEVICE_FAULT;
    return (device->status == DEVICE_OK) ? DRV_STATUS_OK : DRV_STATUS_IO;
}

drv_status_t at24c02_read(device_t *device, void *out, size_t out_size) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    return i2c_mem_read(ctx->i2c, device->address, 0x00, (uint8_t *)out, out_size);
}

drv_status_t at24c02_write(device_t *device, const void *data, size_t data_size) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    return i2c_mem_write(ctx->i2c, device->address, 0x00, (const uint8_t *)data, data_size);
}

drv_status_t at24c02_recover(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    (void)device;
    return i2c_recover_bus(ctx->i2c);
}
