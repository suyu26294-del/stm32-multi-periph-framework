#ifndef GPIO_DRIVER_H
#define GPIO_DRIVER_H

#include "project_types.h"

typedef struct {
    const char *port;
    uint16_t pin;
    bool rising_edge;
    bool falling_edge;
} gpio_irq_cfg_t;

drv_status_t gpio_config_irq(const gpio_irq_cfg_t *cfg);

#endif
