#include "spi_driver.h"

#include <string.h>

drv_status_t spi_init(spi_handle_t *handle, sim_backend_t *backend, drv_mode_t mode) {
    if (handle == NULL || backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }
    memset(handle, 0, sizeof(*handle));
    handle->backend = backend;
    handle->mode = mode;
    return DRV_STATUS_OK;
}

void spi_select(spi_handle_t *handle, bool active) {
    if (handle != NULL) {
        handle->cs_active = active;
    }
}

drv_status_t spi_transfer(spi_handle_t *handle, const uint8_t *tx, uint8_t *rx, size_t len) {
    if (handle == NULL || handle->backend == NULL || !handle->cs_active) {
        return DRV_STATUS_INVALID_ARG;
    }

    handle->backend->metrics.spi_bytes += len;
    if (sim_backend_fault_active(handle->backend, FAULT_SPI_MISMATCH)) {
        handle->backend->metrics.error_count++;
        return DRV_STATUS_IO;
    }

    if (rx != NULL) {
        for (size_t i = 0; i < len; ++i) {
            rx[i] = tx != NULL ? tx[i] : 0xA5;
        }
    }

    return DRV_STATUS_OK;
}
