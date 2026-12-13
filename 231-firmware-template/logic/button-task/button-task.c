#include "button-task/button-task.h"
#include <stddef.h>
#include "platform/platform.h"
#include "systime/systime.h"
#define DEBOUNCE_MS 20
typedef enum { RELEASED, PRESS_PENDING, PRESSED, RELEASE_PENDING } button_state_t;
static button_state_t button_state;
static uint64_t changed_us;
static uint32_t presses;
static button_task_callback_t callback;
void button_task_init(button_task_callback_t on_press)
{
    button_state = RELEASED;
    presses = 0;
    changed_us = systime_us();
    callback = on_press;
}
void button_task_handle(void)
{
    bool pressed = platform_button_read();
    uint64_t now = systime_us();
    switch (button_state) {
        case RELEASED:
            if (pressed) { changed_us = now; button_state = PRESS_PENDING; }
            break;
        case PRESS_PENDING:
            if (!pressed) button_state = RELEASED;
            else if (now - changed_us >= DEBOUNCE_MS * 1000u) {
                button_state = PRESSED;
                ++presses;
                if (callback != NULL) callback();
            }
            break;
        case PRESSED:
            if (!pressed) { changed_us = now; button_state = RELEASE_PENDING; }
            break;
        case RELEASE_PENDING:
            if (pressed) button_state = PRESSED;
            else if (now - changed_us >= DEBOUNCE_MS * 1000u) button_state = RELEASED;
            break;
    }
}
bool button_task_is_pressed(void) { return button_state == PRESSED || button_state == RELEASE_PENDING; }
uint32_t button_task_get_press_count(void) { return presses; }
