#include "can_driver.h"

#include <stdio.h>
#include <string.h>

drv_status_t can_init(can_handle_t *handle, sim_backend_t *backend, uint32_t bitrate) {
    if (handle == NULL || backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }
    memset(handle, 0, sizeof(*handle));
    handle->backend = backend;
    handle->bitrate = bitrate;
    return DRV_STATUS_OK;
}

drv_status_t can_send(can_handle_t *handle, uint32_t id, const uint8_t *data, size_t len) {
    if (handle == NULL || handle->backend == NULL || data == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }

    if (sim_backend_fault_active(handle->backend, FAULT_CAN_BUS_OFF)) {
        handle->backend->metrics.error_count++;
        handle->backend->frames_dropped++;
        return DRV_STATUS_IO;
    }

    handle->backend->metrics.can_frames++;
    handle->backend->frames_sent++;
    handle->backend->can_queue_depth = (uint32_t)(len % 7U);
    if (handle->backend->can_queue_depth > handle->backend->metrics.max_can_queue_depth) {
        handle->backend->metrics.max_can_queue_depth = handle->backend->can_queue_depth;
    }
    snprintf(handle->backend->last_can_payload, sizeof(handle->backend->last_can_payload),
             "id=0x%03X len=%u payload=%02X%02X%02X", id, (unsigned)len, data[0], len > 1 ? data[1] : 0U, len > 2 ? data[2] : 0U);
    return DRV_STATUS_OK;
}

drv_status_t can_recover(can_handle_t *handle) {
    if (handle == NULL || handle->backend == NULL) {
        return DRV_STATUS_INVALID_ARG;
    }
    sim_backend_clear_fault(handle->backend, FAULT_CAN_BUS_OFF);
    handle->backend->metrics.recovery_count++;
    return DRV_STATUS_RECOVERED;
}
