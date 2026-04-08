#ifndef SPI_DRIVER_H
#define SPI_DRIVER_H

#include "project_types.h"
#include "sim_backend.h"

typedef struct {
    sim_backend_t *backend;
    drv_mode_t mode;
    bool cs_active;
} spi_handle_t;

drv_status_t spi_init(spi_handle_t *handle, sim_backend_t *backend, drv_mode_t mode);
void spi_select(spi_handle_t *handle, bool active);
drv_status_t spi_transfer(spi_handle_t *handle, const uint8_t *tx, uint8_t *rx, size_t len);

#endif
