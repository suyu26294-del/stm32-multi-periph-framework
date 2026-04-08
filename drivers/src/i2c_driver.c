#include "i2c_driver.h"

#include <string.h>

enum {
    MPU6050_ADDR = 0x68,
    AT24C02_ADDR = 0x50,
    BH1750_ADDR = 0x23,
};

drv_status_t i2c_init(i2c_handle_t *handle, sim_backend_t *backend, uint32_t timeout_ms) {
    if (handle == NULL || backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }

    memset(handle, 0, sizeof(*handle));
    handle->backend = backend;
    handle->timeout_ms = timeout_ms;
    return DRV_STATUS_OK;
}

drv_status_t i2c_probe(i2c_handle_t *handle, uint8_t addr) {
    if (handle == NULL || handle->backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }
    handle->last_addr = addr;
    handle->backend->metrics.i2c_transactions++;

    if (sim_backend_fault_active(handle->backend, FAULT_I2C_STUCK_BUS)) {
        return DRV_STATUS_BUSY;
    }
    if (sim_backend_fault_active(handle->backend, FAULT_I2C_NACK)) {
        return DRV_STATUS_IO;
    }

    return (addr == MPU6050_ADDR || addr == AT24C02_ADDR || addr == BH1750_ADDR) ? DRV_STATUS_OK : DRV_STATUS_IO;
}

drv_status_t i2c_mem_read(i2c_handle_t *handle, uint8_t addr, uint8_t reg, uint8_t *data, size_t len) {
    if (handle == NULL || handle->backend == NULL || data == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }

    drv_status_t probe_status = i2c_probe(handle, addr);
    if (probe_status != DRV_STATUS_OK) {
        return probe_status;
    }

    if (addr == AT24C02_ADDR) {
        for (size_t i = 0; i < len; ++i) {
            data[i] = handle->backend->eeprom[(uint8_t)(reg + i)];
        }
        return DRV_STATUS_OK;
    }

    if (addr == MPU6050_ADDR && len >= 6U) {
        const sensor_frame_t *sensor = &handle->backend->latest_sensor;
        int16_t accel_raw[3] = {
            (int16_t)(sensor->accel_g[0] * 16384.0f),
            (int16_t)(sensor->accel_g[1] * 16384.0f),
            (int16_t)(sensor->accel_g[2] * 16384.0f),
        };
        for (size_t i = 0; i < 3U; ++i) {
            data[2U * i] = (uint8_t)((accel_raw[i] >> 8) & 0xFF);
            data[2U * i + 1U] = (uint8_t)(accel_raw[i] & 0xFF);
        }
        return DRV_STATUS_OK;
    }

    if (addr == BH1750_ADDR && len >= 2U) {
        const uint16_t lux_raw = (uint16_t)(handle->backend->latest_sensor.lux * 1.2f);
        data[0] = (uint8_t)((lux_raw >> 8) & 0xFF);
        data[1] = (uint8_t)(lux_raw & 0xFF);
        return DRV_STATUS_OK;
    }

    memset(data, 0, len);
    return DRV_STATUS_OK;
}

drv_status_t i2c_mem_write(i2c_handle_t *handle, uint8_t addr, uint8_t reg, const uint8_t *data, size_t len) {
    if (handle == NULL || handle->backend == NULL || (len > 0 && data == NULL)) {
        return DRV_STATUS_INVALID_ARG;
    }

    drv_status_t probe_status = i2c_probe(handle, addr);
    if (probe_status != DRV_STATUS_OK) {
        return probe_status;
    }

    if (addr == AT24C02_ADDR) {
        for (size_t i = 0; i < len; ++i) {
            handle->backend->eeprom[(uint8_t)(reg + i)] = data[i];
        }
    }
    return DRV_STATUS_OK;
}

drv_status_t i2c_recover_bus(i2c_handle_t *handle) {
    if (handle == NULL || handle->backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }
    sim_backend_clear_fault(handle->backend, FAULT_I2C_STUCK_BUS);
    handle->backend->metrics.recovery_count++;
    return DRV_STATUS_RECOVERED;
}
