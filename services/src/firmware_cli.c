#include "firmware_cli.h"

#include "board.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *mode_to_string(drv_mode_t mode) {
    switch (mode) {
        case DRV_MODE_BLOCKING: return "blocking";
        case DRV_MODE_IRQ: return "irq";
        case DRV_MODE_DMA: return "dma";
    }
    return "unknown";
}

static fault_type_t parse_fault_name(const char *name) {
    if (strcmp(name, "i2c_nack") == 0) return FAULT_I2C_NACK;
    if (strcmp(name, "i2c_stuck") == 0) return FAULT_I2C_STUCK_BUS;
    if (strcmp(name, "uart_overrun") == 0) return FAULT_UART_OVERRUN;
    if (strcmp(name, "uart_dma_timeout") == 0) return FAULT_UART_DMA_TIMEOUT;
    if (strcmp(name, "spi_mismatch") == 0) return FAULT_SPI_MISMATCH;
    if (strcmp(name, "can_bus_off") == 0) return FAULT_CAN_BUS_OFF;
    if (strcmp(name, "selftest_fail") == 0) return FAULT_DEVICE_SELFTEST_FAIL;
    return FAULT_NONE;
}

drv_status_t cli_dispatch(app_context_t *ctx, const char *command, char *response, size_t response_size) {
    if (ctx == NULL || command == NULL || response == NULL || response_size == 0U) {
        return DRV_STATUS_INVALID_ARG;
    }

    ctx->backend->cli_commands_handled++;

    if (strcmp(command, "help") == 0) {
        snprintf(response, response_size,
                 "help board uart mode <blocking|irq|dma> i2c scan imu read eeprom test light read oled demo can ping health selftest inject fault <name> <ms> bench status");
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "board") == 0) {
        const board_config_t *board = bsp_get_board_info();
        snprintf(response, response_size, "%s sysclk=%u cli=%u can=%s oled=%s",
                 board->name, board->sysclk_hz, board->cli_baudrate, board->enable_can ? "on" : "off", board->enable_oled ? "on" : "off");
        return DRV_STATUS_OK;
    }
    if (strncmp(command, "uart mode ", 10) == 0) {
        const char *mode = command + 10;
        drv_mode_t target = DRV_MODE_DMA;
        if (strcmp(mode, "blocking") == 0) {
            target = DRV_MODE_BLOCKING;
        } else if (strcmp(mode, "irq") == 0) {
            target = DRV_MODE_IRQ;
        } else if (strcmp(mode, "dma") == 0) {
            target = DRV_MODE_DMA;
        } else {
            snprintf(response, response_size, "invalid uart mode");
            return DRV_STATUS_INVALID_ARG;
        }
        uart_set_mode(&ctx->uart, target);
        snprintf(response, response_size, "uart mode=%s", mode_to_string(ctx->uart.mode));
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "i2c scan") == 0) {
        drv_status_t imu = i2c_probe(&ctx->i2c, 0x68);
        drv_status_t eeprom = i2c_probe(&ctx->i2c, 0x50);
        drv_status_t light = i2c_probe(&ctx->i2c, 0x23);
        snprintf(response, response_size, "0x68=%s 0x50=%s 0x23=%s",
                 imu == DRV_STATUS_OK ? "ok" : "fail",
                 eeprom == DRV_STATUS_OK ? "ok" : "fail",
                 light == DRV_STATUS_OK ? "ok" : "fail");
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "imu read") == 0) {
        sensor_frame_t frame;
        if (ctx->devices.imu.ops->read(&ctx->devices.imu, &frame, sizeof(frame)) != DRV_STATUS_OK) {
            snprintf(response, response_size, "imu read failed");
            return DRV_STATUS_IO;
        }
        snprintf(response, response_size, "imu ax=%.2f ay=%.2f az=%.2f temp=%.2f",
                 frame.accel_g[0], frame.accel_g[1], frame.accel_g[2], frame.temperature_c);
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "eeprom test") == 0) {
        const uint8_t pattern[4] = { 0x10, 0x20, 0x30, 0x40 };
        uint8_t readback[4] = {0};
        if (ctx->devices.eeprom.ops->write(&ctx->devices.eeprom, pattern, sizeof(pattern)) != DRV_STATUS_OK ||
            ctx->devices.eeprom.ops->read(&ctx->devices.eeprom, readback, sizeof(readback)) != DRV_STATUS_OK) {
            snprintf(response, response_size, "eeprom fail");
            return DRV_STATUS_IO;
        }
        snprintf(response, response_size, "eeprom ok %02X%02X%02X%02X", readback[0], readback[1], readback[2], readback[3]);
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "light read") == 0) {
        float lux = 0.0f;
        if (ctx->devices.light.ops->read(&ctx->devices.light, &lux, sizeof(lux)) != DRV_STATUS_OK) {
            snprintf(response, response_size, "light read failed");
            return DRV_STATUS_IO;
        }
        snprintf(response, response_size, "light lux=%.1f", lux);
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "oled demo") == 0) {
        const char *text = "OLED demo active";
        drv_status_t status = ctx->devices.display.ops->write(&ctx->devices.display, text, strlen(text));
        snprintf(response, response_size, "%s", status == DRV_STATUS_OK ? "oled demo ok" : "oled demo failed");
        return status;
    }
    if (strcmp(command, "can ping") == 0) {
        const uint8_t payload[8] = { 'P', 'I', 'N', 'G', 0, 1, 2, 3 };
        drv_status_t status = can_send(&ctx->can, 0x155, payload, sizeof(payload));
        snprintf(response, response_size, "%s", status == DRV_STATUS_OK ? "can ping ok" : "can ping failed");
        return status;
    }
    if (strcmp(command, "health") == 0) {
        snprintf(response, response_size, "uptime=%llu errors=%u recov=%u q=%u jitter_p95=%.3f",
                 (unsigned long long)ctx->backend->latest_health.uptime_ms,
                 ctx->backend->latest_health.error_count,
                 ctx->backend->latest_health.recovery_count,
                 ctx->backend->latest_health.uart_queue_depth + ctx->backend->latest_health.can_queue_depth,
                 ctx->backend->latest_health.jitter_p95_ms);
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "selftest") == 0) {
        drv_status_t status = device_registry_self_test(&ctx->devices);
        snprintf(response, response_size, "SELFTEST %s", status == DRV_STATUS_OK ? "PASS" : "FAIL");
        return status;
    }
    if (strncmp(command, "inject fault ", 13) == 0) {
        char fault_name[32];
        unsigned duration = 0U;
        if (sscanf(command + 13, "%31s %u", fault_name, &duration) < 1) {
            snprintf(response, response_size, "inject fault usage");
            return DRV_STATUS_INVALID_ARG;
        }
        fault_type_t fault = parse_fault_name(fault_name);
        if (fault == FAULT_NONE) {
            snprintf(response, response_size, "unknown fault");
            return DRV_STATUS_INVALID_ARG;
        }
        sim_backend_inject_fault(ctx->backend, fault, duration == 0U ? 500U : duration);
        snprintf(response, response_size, "fault injected=%s", fault_name);
        return DRV_STATUS_OK;
    }
    if (strcmp(command, "bench status") == 0) {
        bench_metric_t metric = app_context_collect_metric(ctx, "cli");
        snprintf(response, response_size, "thr=%.1f latency=%.3f err=%u sent=%u drop=%u",
                 metric.throughput_bps, metric.latency_ms, metric.error_count, metric.frames_sent, metric.frames_dropped);
        return DRV_STATUS_OK;
    }

    snprintf(response, response_size, "unknown command");
    return DRV_STATUS_INVALID_ARG;
}
