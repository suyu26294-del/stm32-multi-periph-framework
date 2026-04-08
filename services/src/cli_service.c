#include "firmware_cli.h"

drv_status_t cli_service_run(app_context_t *ctx, const char *command, char *response, size_t response_size) {
    return cli_dispatch(ctx, command, response, response_size);
}
