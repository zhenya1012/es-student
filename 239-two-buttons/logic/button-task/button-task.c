#include "button-task/button-task.h"
#include <stddef.h>
#include "systime/systime.h"
#define DEBOUNCE_MS 20
typedef enum { RELEASED, PRESS_PENDING, PRESSED, RELEASE_PENDING } button_state_t;
typedef struct { button_state_t state; uint64_t changed_us; uint32_t presses; button_task_callback_t callback; } button_t;
static button_t buttons[PLATFORM_BUTTON_COUNT];
void button_task_init(platform_button_t button, button_task_callback_t on_press)
{
    buttons[button] = (button_t){.state=RELEASED,.changed_us=systime_us(),.callback=on_press};
}
static void handle_button(platform_button_t button)
{
    button_t *b = &buttons[button];
    bool pressed = platform_button_read(button);
    uint64_t now = systime_us();
    switch (b->state) {
        case RELEASED:
            if (pressed) { b->changed_us=now; b->state=PRESS_PENDING; }
            break;
        case PRESS_PENDING:
            if (!pressed) b->state=RELEASED;
            else if (now-b->changed_us >= DEBOUNCE_MS*1000u) {
                b->state=PRESSED; ++b->presses;
                if (b->callback != NULL) b->callback();
            }
            break;
        case PRESSED:
            if (!pressed) { b->changed_us=now; b->state=RELEASE_PENDING; }
            break;
        case RELEASE_PENDING:
            if (pressed) b->state=PRESSED;
            else if (now-b->changed_us >= DEBOUNCE_MS*1000u) b->state=RELEASED;
            break;
    }
}
void button_task_handle(void)
{
    for (unsigned i=0; i<PLATFORM_BUTTON_COUNT; ++i) handle_button((platform_button_t)i);
}
bool button_task_is_pressed(platform_button_t button) { return buttons[button].state==PRESSED || buttons[button].state==RELEASE_PENDING; }
uint32_t button_task_get_press_count(platform_button_t button) { return buttons[button].presses; }
