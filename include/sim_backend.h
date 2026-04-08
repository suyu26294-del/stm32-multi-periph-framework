#ifndef SIM_BACKEND_H
#define SIM_BACKEND_H

#include "board.h"
#include "metrics.h"

typedef struct {
    bool dma_done;
    bool irq_pending;
    bool bus_stuck;
    bool bus_off;
    bool overrun;
    bool spi_corruption;
    bool selftest_fail;
    uint32_t injected_until_ms;
} sim_fault_state_t;

typedef struct {
    char text[160];
    uint64_t timestamp_ms;
} sim_event_t;

typedef struct {
    board_config_t board;
    runtime_metrics_t metrics;
    sim_fault_state_t faults;
    sensor_frame_t latest_sensor;
    health_snapshot_t latest_health;
    char latest_cli_response[160];
    char latest_display_line[64];
    char last_can_payload[96];
    char last_uart_payload[160];
    char status_label[32];
    uint8_t eeprom[256];
    uint32_t tick_ms;
    uint32_t uart_queue_depth;
    uint32_t can_queue_depth;
    uint32_t frames_sent;
    uint32_t frames_dropped;
    uint32_t events_emitted;
    uint32_t oled_frame_count;
    uint32_t sensor_reads;
    uint32_t cli_commands_handled;
    uint32_t recovery_latency_ms;
    drv_mode_t uart_mode;
    sim_event_t events[512];
    size_t event_count;
} sim_backend_t;

void sim_backend_init(sim_backend_t *backend, const board_config_t *board);
void sim_backend_tick(sim_backend_t *backend, uint32_t delta_ms);
void sim_backend_log(sim_backend_t *backend, const char *fmt, ...);
void sim_backend_inject_fault(sim_backend_t *backend, fault_type_t fault, uint32_t duration_ms);
void sim_backend_clear_fault(sim_backend_t *backend, fault_type_t fault);
bool sim_backend_fault_active(const sim_backend_t *backend, fault_type_t fault);
void sim_backend_seed_devices(sim_backend_t *backend);

#endif
