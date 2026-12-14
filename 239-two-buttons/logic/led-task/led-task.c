#include "led-task/led-task.h"
#include "platform/platform.h"
#include "systime/systime.h"
static led_state_t led_state;
static uint32_t led_period_ms;
static uint64_t last_us;
static bool led_on;
static void set_output(bool on)
{
    led_on = on;
    platform_led_set(on);
}
void led_task_init(void)
{
    led_period_ms = 1000;
    led_task_set_state(LED_STATE_BLINK);
}
void led_task_set_state(led_state_t state)
{
    led_state = state;
    switch (state) {
        case LED_STATE_OFF: set_output(false); break;
        case LED_STATE_ON: set_output(true); break;
        case LED_STATE_BLINK: set_output(true); last_us = systime_us(); break;
    }
}
led_state_t led_task_get_state(void) { return led_state; }
bool led_task_set_period_ms(uint32_t period_ms)
{
    if (!period_ms) return false;
    led_period_ms = period_ms;
    last_us = systime_us();
    return true;
}
uint32_t led_task_get_period_ms(void) { return led_period_ms; }
void led_task_next_state(void)
{
    led_task_set_state((led_state_t)((led_state + 1) % 3));
}
void led_task_handle(void)
{
    switch (led_state) {
        case LED_STATE_OFF: case LED_STATE_ON: break;
        case LED_STATE_BLINK:
            if (systime_period_elapsed(&last_us, (uint64_t)led_period_ms * 500)) set_output(!led_on);
            break;
    }
}

void led_task_next_period(void)
{
    uint32_t period = led_task_get_period_ms();
    if (period == 250) led_task_set_period_ms(500);
    else if (period == 500) led_task_set_period_ms(1000);
    else led_task_set_period_ms(250);
}

void led_task_blink(void)
{
    led_task_set_state(LED_STATE_BLINK);
}
