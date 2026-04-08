#include "firmware_cli.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static fault_type_t parse_fault(const char *text) {
    if (strcmp(text, "i2c_nack") == 0) return FAULT_I2C_NACK;
    if (strcmp(text, "i2c_stuck") == 0) return FAULT_I2C_STUCK_BUS;
    if (strcmp(text, "uart_overrun") == 0) return FAULT_UART_OVERRUN;
    if (strcmp(text, "uart_dma_timeout") == 0) return FAULT_UART_DMA_TIMEOUT;
    if (strcmp(text, "spi_mismatch") == 0) return FAULT_SPI_MISMATCH;
    if (strcmp(text, "can_bus_off") == 0) return FAULT_CAN_BUS_OFF;
    if (strcmp(text, "selftest_fail") == 0) return FAULT_DEVICE_SELFTEST_FAIL;
    return FAULT_NONE;
}

static void write_metric_json(FILE *stream, const bench_metric_t *metric) {
    fprintf(stream,
            "{\"timestamp\":%llu,\"scenario\":\"%s\",\"throughput_bps\":%.2f,\"latency_ms\":%.3f,"
            "\"error_count\":%u,\"recovery_ms\":%.2f,\"queue_depth\":%u,\"task_jitter_ms\":%.3f,"
            "\"frames_sent\":%u,\"frames_dropped\":%u,\"device_status\":{\"imu\":%d,\"eeprom\":%d,\"light\":%d,\"display\":%d}}\n",
            (unsigned long long)metric->timestamp_ms,
            metric->scenario ? metric->scenario : "default",
            metric->throughput_bps,
            metric->latency_ms,
            metric->error_count,
            metric->recovery_ms,
            metric->queue_depth,
            metric->task_jitter_ms,
            metric->frames_sent,
            metric->frames_dropped,
            metric->imu_status,
            metric->eeprom_status,
            metric->light_status,
            metric->display_status);
}

int main(int argc, char **argv) {
    board_id_t board_id = BOARD_REV_B;
    const char *scenario = "baseline";
    const char *out_path = NULL;
    const char *uart_mode = "dma";
    uint32_t duration_ms = 60000U;
    uint32_t step_ms = 10U;
    fault_type_t fault = FAULT_NONE;
    uint32_t fault_duration_ms = 0U;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--board") == 0 && i + 1 < argc) {
            board_id = (strcmp(argv[++i], "rev_a") == 0) ? BOARD_REV_A : BOARD_REV_B;
        } else if (strcmp(argv[i], "--scenario") == 0 && i + 1 < argc) {
            scenario = argv[++i];
        } else if (strcmp(argv[i], "--uart-mode") == 0 && i + 1 < argc) {
            uart_mode = argv[++i];
        } else if (strcmp(argv[i], "--duration-ms") == 0 && i + 1 < argc) {
            duration_ms = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--step-ms") == 0 && i + 1 < argc) {
            step_ms = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--fault") == 0 && i + 1 < argc) {
            fault = parse_fault(argv[++i]);
        } else if (strcmp(argv[i], "--fault-duration-ms") == 0 && i + 1 < argc) {
            fault_duration_ms = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_path = argv[++i];
        }
    }

    app_context_t ctx;
    if (app_context_init(&ctx, board_id) != DRV_STATUS_OK) {
        fprintf(stderr, "failed to initialize application context\n");
        return 1;
    }

    if (strcmp(uart_mode, "blocking") == 0) {
        uart_set_mode(&ctx.uart, DRV_MODE_BLOCKING);
    } else if (strcmp(uart_mode, "irq") == 0) {
        uart_set_mode(&ctx.uart, DRV_MODE_IRQ);
    } else {
        uart_set_mode(&ctx.uart, DRV_MODE_DMA);
    }

    if (fault != FAULT_NONE) {
        sim_backend_inject_fault(ctx.backend, fault, fault_duration_ms == 0U ? 500U : fault_duration_ms);
    }

    FILE *out = stdout;
    if (out_path != NULL) {
        out = fopen(out_path, "w");
        if (out == NULL) {
            fprintf(stderr, "failed to open output path: %s\n", out_path);
            return 2;
        }
    }

    for (uint32_t now_ms = step_ms; now_ms <= duration_ms; now_ms += step_ms) {
        app_context_step(&ctx, now_ms);
        if ((now_ms % 1000U) == 0U) {
            bench_metric_t metric = app_context_collect_metric(&ctx, scenario);
            write_metric_json(out, &metric);
        }
    }

    if (out != stdout) {
        fclose(out);
    }
    return 0;
}
