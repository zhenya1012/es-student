#include "button-task/button-task.h"
#include <stddef.h>
#include "systime/systime.h"
#define DEBOUNCE_US 20000
#define LONG_PRESS_US 1000000

typedef enum { RELEASED, PRESS_PENDING, PRESSED, RELEASE_PENDING } button_state_t;
typedef struct {
    button_state_t state;
    uint64_t changed_us;
    uint64_t pressed_us;
    uint32_t presses;
    bool long_reported;
    button_task_callback_t on_press;
    button_task_callback_t on_long_press;
} button_t;
static button_t buttons[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t button, button_task_callback_t on_press,
                      button_task_callback_t on_long_press)
{
    buttons[button] = (button_t){.state = RELEASED,
        .changed_us = systime_us(), .on_press = on_press,
        .on_long_press = on_long_press};
}

static void handle_button(platform_button_t button)
{
    button_t *b = &buttons[button];
    bool pressed = platform_button_read(button);
    uint64_t now = systime_us();
    switch (b->state) {
        case RELEASED:
            if (pressed) {
                b->changed_us = now;
                b->state = PRESS_PENDING;
            }
            break;
        case PRESS_PENDING:
            if (!pressed) b->state = RELEASED;
            else if (now - b->changed_us >= DEBOUNCE_US) {
                b->state = PRESSED;
                b->pressed_us = now;
                b->long_reported = false;
                ++b->presses;
                if (b->on_long_press == NULL && b->on_press != NULL)
                    b->on_press();
            }
            break;
        case PRESSED:
            if (!pressed) {
                b->changed_us = now;
                b->state = RELEASE_PENDING;
            } else if (b->on_long_press != NULL && !b->long_reported &&
                       now - b->pressed_us >= LONG_PRESS_US) {
                b->long_reported = true;
                b->on_long_press();
            }
            break;
        case RELEASE_PENDING:
            if (pressed) b->state = PRESSED;
            else if (now - b->changed_us >= DEBOUNCE_US) {
                b->state = RELEASED;
                if (b->on_long_press != NULL && !b->long_reported &&
                    b->on_press != NULL) b->on_press();
            }
            break;
    }
}

void button_task_handle(void)
{
    for (unsigned i = 0; i < PLATFORM_BUTTON_COUNT; ++i)
        handle_button((platform_button_t)i);
}
bool button_task_is_pressed(platform_button_t button)
{
    return buttons[button].state == PRESSED || buttons[button].state == RELEASE_PENDING;
}
uint32_t button_task_get_press_count(platform_button_t button)
{
    return buttons[button].presses;
}
