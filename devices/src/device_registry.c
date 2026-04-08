#include "device_registry.h"

#include <string.h>

drv_status_t mpu6050_init(device_t *device);
drv_status_t mpu6050_self_test(device_t *device);
drv_status_t mpu6050_read(device_t *device, void *out, size_t out_size);
drv_status_t mpu6050_recover(device_t *device);

drv_status_t at24c02_init(device_t *device);
drv_status_t at24c02_self_test(device_t *device);
drv_status_t at24c02_read(device_t *device, void *out, size_t out_size);
drv_status_t at24c02_write(device_t *device, const void *data, size_t data_size);
drv_status_t at24c02_recover(device_t *device);

drv_status_t bh1750_init(device_t *device);
drv_status_t bh1750_self_test(device_t *device);
drv_status_t bh1750_read(device_t *device, void *out, size_t out_size);
drv_status_t bh1750_recover(device_t *device);

drv_status_t ssd1306_init(device_t *device);
drv_status_t ssd1306_self_test(device_t *device);
drv_status_t ssd1306_read(device_t *device, void *out, size_t out_size);
drv_status_t ssd1306_write(device_t *device, const void *data, size_t data_size);
drv_status_t ssd1306_recover(device_t *device);

static const device_ops_t k_imu_ops = {
    .init = mpu6050_init,
    .self_test = mpu6050_self_test,
    .read = mpu6050_read,
    .write = NULL,
    .recover = mpu6050_recover,
};

static const device_ops_t k_eeprom_ops = {
    .init = at24c02_init,
    .self_test = at24c02_self_test,
    .read = at24c02_read,
    .write = at24c02_write,
    .recover = at24c02_recover,
};

static const device_ops_t k_light_ops = {
    .init = bh1750_init,
    .self_test = bh1750_self_test,
    .read = bh1750_read,
    .write = NULL,
    .recover = bh1750_recover,
};

static const device_ops_t k_display_ops = {
    .init = ssd1306_init,
    .self_test = ssd1306_self_test,
    .read = ssd1306_read,
    .write = ssd1306_write,
    .recover = ssd1306_recover,
};

void device_registry_init(device_registry_t *registry, device_bus_context_t *ctx) {
    memset(registry, 0, sizeof(*registry));
    registry->imu = (device_t){ .name = "mpu6050", .status = DEVICE_WARN, .address = 0x68, .ctx = ctx, .ops = &k_imu_ops };
    registry->eeprom = (device_t){ .name = "at24c02", .status = DEVICE_WARN, .address = 0x50, .ctx = ctx, .ops = &k_eeprom_ops };
    registry->light = (device_t){ .name = "bh1750", .status = DEVICE_WARN, .address = 0x23, .ctx = ctx, .ops = &k_light_ops };
    registry->display = (device_t){ .name = "ssd1306", .status = DEVICE_WARN, .address = 0x3C, .ctx = ctx, .ops = &k_display_ops };
}

drv_status_t device_registry_self_test(device_registry_t *registry) {
    device_t *devices[] = { &registry->imu, &registry->eeprom, &registry->light, &registry->display };
    drv_status_t result = DRV_STATUS_OK;
    for (size_t i = 0; i < ARRAY_SIZE(devices); ++i) {
        if (devices[i]->ops->init(devices[i]) != DRV_STATUS_OK || devices[i]->ops->self_test(devices[i]) != DRV_STATUS_OK) {
            devices[i]->status = DEVICE_FAULT;
            result = DRV_STATUS_IO;
        } else {
            devices[i]->status = DEVICE_OK;
        }
    }
    return result;
}
