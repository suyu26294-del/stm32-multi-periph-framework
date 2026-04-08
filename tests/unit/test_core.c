#include "firmware_cli.h"

#include <assert.h>
#include <string.h>

int main(void) {
    app_context_t ctx;
    assert(app_context_init(&ctx, BOARD_REV_A) == DRV_STATUS_OK);

    assert(uart_set_mode(&ctx.uart, DRV_MODE_IRQ) == DRV_STATUS_OK);
    assert(ctx.backend->uart_mode == DRV_MODE_IRQ);

    char response[128];
    assert(app_context_run_cli(&ctx, "board", response, sizeof(response)) == DRV_STATUS_OK);
    assert(strstr(response, "board_rev_a") != NULL);

    sim_backend_inject_fault(ctx.backend, FAULT_I2C_STUCK_BUS, 100U);
    assert(i2c_probe(&ctx.i2c, 0x68) == DRV_STATUS_BUSY);
    assert(i2c_recover_bus(&ctx.i2c) == DRV_STATUS_RECOVERED);

    return 0;
}
