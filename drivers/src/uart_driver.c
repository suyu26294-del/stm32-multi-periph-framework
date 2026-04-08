#include "uart_driver.h"

#include <string.h>

drv_status_t uart_init(uart_handle_t *handle, sim_backend_t *backend, uint32_t baudrate, drv_mode_t mode) {
    if (handle == NULL || backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }

    memset(handle, 0, sizeof(*handle));
    handle->backend = backend;
    handle->baudrate = baudrate;
    handle->mode = mode;
    backend->uart_mode = mode;
    return DRV_STATUS_OK;
}

drv_status_t uart_set_mode(uart_handle_t *handle, drv_mode_t mode) {
    if (handle == NULL || handle->backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }
    handle->mode = mode;
    handle->backend->uart_mode = mode;
    return DRV_STATUS_OK;
}

static size_t ring_free_space(const uart_handle_t *handle) {
    const size_t depth = handle->tx_head - handle->tx_tail;
    return sizeof(handle->tx_ring) - depth;
}

drv_status_t uart_write(uart_handle_t *handle, const uint8_t *data, size_t len) {
    if (handle == NULL || handle->backend == NULL || (len > 0 && data == NULL)) {
        return DRV_STATUS_INVALID_ARG;
    }

    if (sim_backend_fault_active(handle->backend, FAULT_UART_OVERRUN)) {
        handle->backend->metrics.error_count++;
        handle->backend->metrics.max_uart_queue_depth = (uint32_t)uart_queue_depth(handle);
        return DRV_STATUS_OVERFLOW;
    }
    if (handle->mode == DRV_MODE_DMA && sim_backend_fault_active(handle->backend, FAULT_UART_DMA_TIMEOUT)) {
        handle->backend->metrics.error_count++;
        return DRV_STATUS_TIMEOUT;
    }

    if (ring_free_space(handle) < len) {
        handle->backend->frames_dropped++;
        handle->backend->metrics.error_count++;
        return DRV_STATUS_BUSY;
    }

    for (size_t i = 0; i < len; ++i) {
        handle->tx_ring[handle->tx_head % sizeof(handle->tx_ring)] = data[i];
        handle->tx_head++;
    }

    handle->backend->uart_queue_depth = (uint32_t)uart_queue_depth(handle);
    if (handle->backend->uart_queue_depth > handle->backend->metrics.max_uart_queue_depth) {
        handle->backend->metrics.max_uart_queue_depth = handle->backend->uart_queue_depth;
    }
    handle->backend->metrics.uart_bytes += len;

    const size_t capped = len < sizeof(handle->backend->last_uart_payload) - 1 ? len : sizeof(handle->backend->last_uart_payload) - 1;
    memcpy(handle->backend->last_uart_payload, data, capped);
    handle->backend->last_uart_payload[capped] = '\0';

    if (handle->mode == DRV_MODE_BLOCKING || handle->mode == DRV_MODE_DMA) {
        handle->tx_tail = handle->tx_head;
    } else {
        const size_t drain = len;
        handle->tx_tail += drain;
    }

    handle->backend->uart_queue_depth = (uint32_t)uart_queue_depth(handle);
    return DRV_STATUS_OK;
}

size_t uart_queue_depth(const uart_handle_t *handle) {
    return (handle == NULL) ? 0U : (handle->tx_head - handle->tx_tail);
}
