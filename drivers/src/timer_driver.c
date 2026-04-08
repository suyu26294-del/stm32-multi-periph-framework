#include "timer_driver.h"

void timer_init(timer_handle_t *timer, uint32_t interval_ms) {
    if (timer != NULL) {
        timer->interval_ms = interval_ms;
        timer->last_run_ms = 0U;
    }
}

bool timer_expired(timer_handle_t *timer, uint32_t now_ms) {
    if (timer == NULL) {
        return false;
    }
    if ((now_ms - timer->last_run_ms) >= timer->interval_ms) {
        timer->last_run_ms = now_ms;
        return true;
    }
    return false;
}
