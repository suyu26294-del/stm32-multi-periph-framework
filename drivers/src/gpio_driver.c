#include "gpio_driver.h"

drv_status_t gpio_config_irq(const gpio_irq_cfg_t *cfg) {
    return (cfg == NULL || cfg->port == NULL) ? DRV_STATUS_INVALID_ARG : DRV_STATUS_OK;
}
