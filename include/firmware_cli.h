#ifndef FIRMWARE_CLI_H
#define FIRMWARE_CLI_H

#include "service_runtime.h"

drv_status_t cli_dispatch(app_context_t *ctx, const char *command, char *response, size_t response_size);

#endif
