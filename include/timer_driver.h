#ifndef TIMER_DRIVER_H
#define TIMER_DRIVER_H

#include "project_types.h"

typedef struct {
    uint32_t interval_ms;
    uint32_t last_run_ms;
} timer_handle_t;

void timer_init(timer_handle_t *timer, uint32_t interval_ms);
bool timer_expired(timer_handle_t *timer, uint32_t now_ms);

#endif
