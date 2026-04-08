#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H

#include "project_types.h"
#include "sim_backend.h"

typedef struct {
    sim_backend_t *backend;
    uint32_t bitrate;
} can_handle_t;

drv_status_t can_init(can_handle_t *handle, sim_backend_t *backend, uint32_t bitrate);
drv_status_t can_send(can_handle_t *handle, uint32_t id, const uint8_t *data, size_t len);
drv_status_t can_recover(can_handle_t *handle);

#endif
