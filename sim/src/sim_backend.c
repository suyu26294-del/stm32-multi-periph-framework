#include "sim_backend.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void sim_backend_seed_devices(sim_backend_t *backend) {
    memset(backend->eeprom, 0xFF, sizeof(backend->eeprom));
    backend->latest_sensor.accel_g[0] = 0.02f;
    backend->latest_sensor.accel_g[1] = -0.01f;
    backend->latest_sensor.accel_g[2] = 0.98f;
    backend->latest_sensor.gyro_dps[0] = 0.1f;
    backend->latest_sensor.gyro_dps[1] = 0.2f;
    backend->latest_sensor.gyro_dps[2] = 0.3f;
    backend->latest_sensor.temperature_c = 26.5f;
    backend->latest_sensor.lux = 320.0f;
    snprintf(backend->latest_display_line, sizeof(backend->latest_display_line), "Booting...");
}

void sim_backend_init(sim_backend_t *backend, const board_config_t *board) {
    memset(backend, 0, sizeof(*backend));
    backend->board = *board;
    snprintf(backend->status_label, sizeof(backend->status_label), "idle");
    backend->uart_mode = DRV_MODE_DMA;
    backend->faults.dma_done = true;
    sim_backend_seed_devices(backend);
    sim_backend_log(backend, "boot board=%s baud=%u", board->name, board->cli_baudrate);
}

void sim_backend_tick(sim_backend_t *backend, uint32_t delta_ms) {
    backend->tick_ms += delta_ms;
    backend->latest_sensor.accel_g[0] = 0.10f + (float)((backend->tick_ms % 50U) / 1000.0);
    backend->latest_sensor.accel_g[1] = -0.05f + (float)((backend->tick_ms % 70U) / 1500.0);
    backend->latest_sensor.accel_g[2] = 0.98f;
    backend->latest_sensor.temperature_c = 26.0f + (float)((backend->tick_ms % 250U) / 100.0);
    backend->latest_sensor.lux = 280.0f + (float)(backend->tick_ms % 400U);

    if (backend->faults.injected_until_ms != 0U && backend->tick_ms >= backend->faults.injected_until_ms) {
        memset(&backend->faults, 0, sizeof(backend->faults));
        backend->faults.dma_done = true;
        backend->recovery_latency_ms = 120U;
        sim_backend_log(backend, "fault window cleared");
    }
}

void sim_backend_log(sim_backend_t *backend, const char *fmt, ...) {
    if (backend->event_count >= ARRAY_SIZE(backend->events)) {
        return;
    }
    sim_event_t *event = &backend->events[backend->event_count++];
    event->timestamp_ms = backend->tick_ms;
    va_list args;
    va_start(args, fmt);
    vsnprintf(event->text, sizeof(event->text), fmt, args);
    va_end(args);
}

void sim_backend_inject_fault(sim_backend_t *backend, fault_type_t fault, uint32_t duration_ms) {
    backend->faults.injected_until_ms = backend->tick_ms + duration_ms;
    switch (fault) {
        case FAULT_I2C_NACK: backend->faults.irq_pending = true; break;
        case FAULT_I2C_STUCK_BUS: backend->faults.bus_stuck = true; break;
        case FAULT_UART_OVERRUN: backend->faults.overrun = true; break;
        case FAULT_UART_DMA_TIMEOUT: backend->faults.dma_done = false; break;
        case FAULT_SPI_MISMATCH: backend->faults.spi_corruption = true; break;
        case FAULT_CAN_BUS_OFF: backend->faults.bus_off = true; break;
        case FAULT_DEVICE_SELFTEST_FAIL: backend->faults.selftest_fail = true; break;
        case FAULT_NONE: break;
    }
    backend->latest_health.active_fault = fault;
    sim_backend_log(backend, "fault inject type=%d duration=%u", (int)fault, duration_ms);
}

void sim_backend_clear_fault(sim_backend_t *backend, fault_type_t fault) {
    switch (fault) {
        case FAULT_I2C_NACK: backend->faults.irq_pending = false; break;
        case FAULT_I2C_STUCK_BUS: backend->faults.bus_stuck = false; break;
        case FAULT_UART_OVERRUN: backend->faults.overrun = false; break;
        case FAULT_UART_DMA_TIMEOUT: backend->faults.dma_done = true; break;
        case FAULT_SPI_MISMATCH: backend->faults.spi_corruption = false; break;
        case FAULT_CAN_BUS_OFF: backend->faults.bus_off = false; break;
        case FAULT_DEVICE_SELFTEST_FAIL: backend->faults.selftest_fail = false; break;
        case FAULT_NONE: break;
    }
    if (backend->latest_health.active_fault == fault) {
        backend->latest_health.active_fault = FAULT_NONE;
    }
}

bool sim_backend_fault_active(const sim_backend_t *backend, fault_type_t fault) {
    switch (fault) {
        case FAULT_I2C_NACK: return backend->faults.irq_pending;
        case FAULT_I2C_STUCK_BUS: return backend->faults.bus_stuck;
        case FAULT_UART_OVERRUN: return backend->faults.overrun;
        case FAULT_UART_DMA_TIMEOUT: return !backend->faults.dma_done && backend->faults.injected_until_ms != 0U;
        case FAULT_SPI_MISMATCH: return backend->faults.spi_corruption;
        case FAULT_CAN_BUS_OFF: return backend->faults.bus_off;
        case FAULT_DEVICE_SELFTEST_FAIL: return backend->faults.selftest_fail;
        case FAULT_NONE: return false;
    }
    return false;
}
