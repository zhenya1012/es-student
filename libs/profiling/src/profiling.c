#include "profiling/profiling.h"
#include <stddef.h>
#include "systime/systime.h"
typedef struct {
    const char *name;
    uint32_t start_us, count, sum_us, max_us;
    bool running;
} stopwatch_t;
static stopwatch_t stopwatches[PROFILING_STOPWATCH_COUNT];
void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id < PROFILING_STOPWATCH_COUNT) stopwatches[id] = (stopwatch_t){.name = name};
}
#if PROFILING_ENABLED
void profiling_start(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT || !stopwatches[id].name) return;
    stopwatches[id].start_us = (uint32_t)systime_us();
    stopwatches[id].running = true;
}
void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT || !stopwatches[id].running) return;
    stopwatch_t *s = &stopwatches[id];
    uint32_t elapsed = (uint32_t)systime_us() - s->start_us;
    s->running = false;
    s->count++;
    s->sum_us += elapsed;
    if (elapsed > s->max_us) s->max_us = elapsed;
}
#endif
bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_STOPWATCH_COUNT || !stopwatches[id].name || result == NULL) return false;
    stopwatch_t *s = &stopwatches[id];
    *result = (profiling_result_t){s->name,s->count,s->count ? (float)s->sum_us / s->count : 0,s->max_us};
    return true;
}
void profiling_reset(void)
{
    for (uint32_t i = 0; i < PROFILING_STOPWATCH_COUNT; ++i) {
        const char *name = stopwatches[i].name;
        stopwatches[i] = (stopwatch_t){.name = name};
    }
}
