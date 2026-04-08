#include "device.h"

drv_status_t mpu6050_init(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    drv_status_t status = i2c_probe(ctx->i2c, device->address);
    device->status = (status == DRV_STATUS_OK) ? DEVICE_OK : DEVICE_FAULT;
    return status;
}

drv_status_t mpu6050_self_test(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    if (sim_backend_fault_active(ctx->backend, FAULT_DEVICE_SELFTEST_FAIL)) {
        device->status = DEVICE_FAULT;
        return DRV_STATUS_IO;
    }
    device->status = DEVICE_OK;
    return DRV_STATUS_OK;
}

drv_status_t mpu6050_read(device_t *device, void *out, size_t out_size) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    if (out == NULL || out_size < sizeof(sensor_frame_t)) {
        return DRV_STATUS_INVALID_ARG;
    }
    *(sensor_frame_t *)out = ctx->backend->latest_sensor;
    return DRV_STATUS_OK;
}

drv_status_t mpu6050_recover(device_t *device) {
    device_bus_context_t *ctx = (device_bus_context_t *)device->ctx;
    (void)device;
    return i2c_recover_bus(ctx->i2c);
}
