#ifndef I2C_DRIVER_H
#define I2C_DRIVER_H

#include "project_types.h"
#include "sim_backend.h"

typedef struct {
    sim_backend_t *backend;
    uint32_t timeout_ms;
    uint8_t last_addr;
} i2c_handle_t;

drv_status_t i2c_init(i2c_handle_t *handle, sim_backend_t *backend, uint32_t timeout_ms);
drv_status_t i2c_probe(i2c_handle_t *handle, uint8_t addr);
drv_status_t i2c_mem_read(i2c_handle_t *handle, uint8_t addr, uint8_t reg, uint8_t *data, size_t len);
drv_status_t i2c_mem_write(i2c_handle_t *handle, uint8_t addr, uint8_t reg, const uint8_t *data, size_t len);
drv_status_t i2c_recover_bus(i2c_handle_t *handle);

#endif
