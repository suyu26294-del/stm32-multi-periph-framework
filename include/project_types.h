#ifndef PROJECT_TYPES_H
#define PROJECT_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

typedef enum {
    BOARD_REV_A = 0,
    BOARD_REV_B = 1,
} board_id_t;

typedef enum {
    DRV_STATUS_OK = 0,
    DRV_STATUS_BUSY,
    DRV_STATUS_TIMEOUT,
    DRV_STATUS_IO,
    DRV_STATUS_UNSUPPORTED,
    DRV_STATUS_INVALID_ARG,
    DRV_STATUS_OVERFLOW,
    DRV_STATUS_RECOVERED,
} drv_status_t;

typedef enum {
    DRV_MODE_BLOCKING = 0,
    DRV_MODE_IRQ,
    DRV_MODE_DMA,
} drv_mode_t;

typedef enum {
    DEVICE_OK = 0,
    DEVICE_WARN,
    DEVICE_FAULT,
} device_status_t;

typedef enum {
    FAULT_NONE = 0,
    FAULT_I2C_NACK,
    FAULT_I2C_STUCK_BUS,
    FAULT_UART_OVERRUN,
    FAULT_UART_DMA_TIMEOUT,
    FAULT_SPI_MISMATCH,
    FAULT_CAN_BUS_OFF,
    FAULT_DEVICE_SELFTEST_FAIL,
} fault_type_t;

typedef struct {
    uint64_t timestamp_ms;
    const char *scenario;
    double throughput_bps;
    double latency_ms;
    uint32_t error_count;
    double recovery_ms;
    uint32_t queue_depth;
    double task_jitter_ms;
    uint32_t frames_sent;
    uint32_t frames_dropped;
    device_status_t imu_status;
    device_status_t eeprom_status;
    device_status_t light_status;
    device_status_t display_status;
} bench_metric_t;

typedef struct {
    float accel_g[3];
    float gyro_dps[3];
    float temperature_c;
    float lux;
    uint16_t sample_id;
} sensor_frame_t;

typedef struct {
    uint64_t uptime_ms;
    uint32_t error_count;
    uint32_t recovery_count;
    uint32_t uart_queue_depth;
    uint32_t can_queue_depth;
    double jitter_p95_ms;
    fault_type_t active_fault;
} health_snapshot_t;

typedef struct {
    char raw[96];
} cli_command_t;

typedef struct {
    fault_type_t type;
    uint32_t duration_ms;
} fault_inject_cmd_t;

#endif
