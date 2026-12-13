#include "pi-task/pi-task.h"
#include "systime/systime.h"
// 80 terms * about 4.7 us = 376 us, below the 0.5 ms budget.
#define PI_TERMS_PER_CALL 80
static pi_state_t state;
static uint32_t pi_k, pi_terms;
static double sum, sign;
static uint64_t start_us, elapsed_us;
bool pi_task_start(uint32_t terms)
{
    if (state == PI_STATE_RUNNING || !terms) return false;
    pi_k = 0; pi_terms = terms; sum = 0; sign = 1;
    start_us = systime_us(); elapsed_us = 0;
    state = PI_STATE_RUNNING;
    return true;
}
void pi_task_handle(void)
{
    if (state != PI_STATE_RUNNING) return;
    uint32_t end = pi_k + PI_TERMS_PER_CALL;
    if (end < pi_k || end > pi_terms) end = pi_terms;
    while (pi_k < end) {
        sum += sign / (2.0 * pi_k + 1.0);
        sign = -sign;
        ++pi_k;
    }
    if (pi_k == pi_terms) { elapsed_us = systime_us() - start_us; state = PI_STATE_DONE; }
}
pi_state_t pi_task_get_state(void) { return state; }
bool pi_task_get_result(double *value, uint64_t *elapsed_ms)
{
    if (state != PI_STATE_DONE) return false;
    *value = sum * 4.0;
    *elapsed_ms = elapsed_us / 1000;
    return true;
}
