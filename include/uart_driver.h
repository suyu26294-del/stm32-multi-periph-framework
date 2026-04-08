#ifndef UART_DRIVER_H
#define UART_DRIVER_H

#include "project_types.h"
#include "sim_backend.h"

typedef struct {
    drv_mode_t mode;
    uint32_t baudrate;
    uint8_t tx_ring[2048];
    size_t tx_head;
    size_t tx_tail;
    sim_backend_t *backend;
} uart_handle_t;

drv_status_t uart_init(uart_handle_t *handle, sim_backend_t *backend, uint32_t baudrate, drv_mode_t mode);
drv_status_t uart_set_mode(uart_handle_t *handle, drv_mode_t mode);
drv_status_t uart_write(uart_handle_t *handle, const uint8_t *data, size_t len);
size_t uart_queue_depth(const uart_handle_t *handle);

#endif
