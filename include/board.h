#ifndef BOARD_H
#define BOARD_H

#include "project_types.h"

typedef struct {
    const char *name;
    board_id_t board_id;
    uint32_t sysclk_hz;
    uint32_t cli_baudrate;
    bool enable_oled;
    bool enable_can;
    uint8_t usart_instance;
    uint8_t i2c_instance;
    uint8_t spi_instance;
    uint8_t can_instance;
    const char *status_led_port;
    uint16_t status_led_pin;
    const char *button_port;
    uint16_t button_pin;
} board_config_t;

drv_status_t bsp_init(board_id_t board_id);
drv_status_t bsp_recover_bus(board_id_t board_id);
const board_config_t *bsp_get_board_info(void);
const board_config_t *bsp_get_board_info_by_id(board_id_t board_id);

#endif
