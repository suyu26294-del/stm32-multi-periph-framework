#include "board.h"

#include <string.h>

static const board_config_t k_board_configs[] = {
    {
        .name = "board_rev_a",
        .board_id = BOARD_REV_A,
        .sysclk_hz = 168000000U,
        .cli_baudrate = 115200U,
        .enable_oled = true,
        .enable_can = true,
        .usart_instance = 1,
        .i2c_instance = 1,
        .spi_instance = 1,
        .can_instance = 1,
        .status_led_port = "GPIOC",
        .status_led_pin = 13,
        .button_port = "GPIOA",
        .button_pin = 0,
    },
    {
        .name = "board_rev_b",
        .board_id = BOARD_REV_B,
        .sysclk_hz = 168000000U,
        .cli_baudrate = 921600U,
        .enable_oled = true,
        .enable_can = true,
        .usart_instance = 1,
        .i2c_instance = 1,
        .spi_instance = 1,
        .can_instance = 1,
        .status_led_port = "GPIOB",
        .status_led_pin = 7,
        .button_port = "GPIOC",
        .button_pin = 5,
    },
};

static board_config_t g_active_board;

drv_status_t bsp_init(board_id_t board_id) {
    if ((size_t)board_id >= ARRAY_SIZE(k_board_configs)) {
        return DRV_STATUS_INVALID_ARG;
    }

    memcpy(&g_active_board, &k_board_configs[board_id], sizeof(g_active_board));
    return DRV_STATUS_OK;
}

drv_status_t bsp_recover_bus(board_id_t board_id) {
    return ((size_t)board_id < ARRAY_SIZE(k_board_configs)) ? DRV_STATUS_RECOVERED : DRV_STATUS_INVALID_ARG;
}

const board_config_t *bsp_get_board_info(void) {
    return &g_active_board;
}

const board_config_t *bsp_get_board_info_by_id(board_id_t board_id) {
    return ((size_t)board_id < ARRAY_SIZE(k_board_configs)) ? &k_board_configs[board_id] : NULL;
}
