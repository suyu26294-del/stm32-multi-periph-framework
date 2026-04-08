#ifndef DEVICE_H
#define DEVICE_H

#include "i2c_driver.h"
#include "spi_driver.h"

typedef struct device device_t;

typedef struct {
    drv_status_t (*init)(device_t *device);
    drv_status_t (*self_test)(device_t *device);
    drv_status_t (*read)(device_t *device, void *out, size_t out_size);
    drv_status_t (*write)(device_t *device, const void *data, size_t data_size);
    drv_status_t (*recover)(device_t *device);
} device_ops_t;

struct device {
    const char *name;
    device_status_t status;
    uint8_t address;
    void *ctx;
    const device_ops_t *ops;
};

typedef struct {
    i2c_handle_t *i2c;
    spi_handle_t *spi;
    sim_backend_t *backend;
    sensor_frame_t *sensor_cache;
} device_bus_context_t;

#endif
