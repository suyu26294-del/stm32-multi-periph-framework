#ifndef DEVICE_REGISTRY_H
#define DEVICE_REGISTRY_H

#include "device.h"

typedef struct {
    device_t imu;
    device_t eeprom;
    device_t light;
    device_t display;
} device_registry_t;

void device_registry_init(device_registry_t *registry, device_bus_context_t *ctx);
drv_status_t device_registry_self_test(device_registry_t *registry);

#endif
