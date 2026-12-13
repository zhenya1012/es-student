#include "api-commands.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>
#include "firmware.h"
#include "device/device.h"
#include "profiling/profiling.h"
#include "systime/systime.h"
#include "led-task/led-task.h"
#include "button-task/button-task.h"
#include "pi-task/pi-task.h"
static bool no_args(const command_t *command)
{
    if (command->argc == 0) return true;
    printf("error: usage %s\n", command->name);
    return false;
}
static bool parse_u32(const char *text, uint32_t *value)
{
    if (!text || !*text) return false;
    for (const char *p = text; *p; ++p) if (*p < '0' || *p > '9') return false;
    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);
    if (errno == ERANGE || *end || number > UINT32_MAX) return false;
    *value = (uint32_t)number;
    return true;
}
static void cmd_info(const command_t *command)
{
    if (!no_args(command)) return;
    device_info_t info;
    device_get_info(&info);
    printf("name: %s\nversion: %s\nproject: %s\nrepo: %s\n", FIRMWARE_NAME, FIRMWARE_VERSION,FIRMWARE_PROJECT,FIRMWARE_REPO);
    printf("board: %s\nserial: %s\n", info.board,info.serial);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",(unsigned)info.manufacturer,(unsigned)info.part,(unsigned)info.revision);
    printf("pico-sdk: %s\n", info.sdk_version);
}
static void cmd_uptime(const command_t *command)
{
    if (no_args(command)) printf("uptime: %llu ms\n", (unsigned long long)systime_ms());
}
static void print_led(void)
{
    const char *name = "off";
    if (led_task_get_state() == LED_STATE_ON) name = "on";
    if (led_task_get_state() == LED_STATE_BLINK) name = "blink";
    printf("led: %s, period %u ms\n", name, (unsigned)led_task_get_period_ms());
}
static void cmd_led_enable(const command_t *command) { if (no_args(command)) { led_task_set_state(LED_STATE_ON); print_led(); } }
static void cmd_led_disable(const command_t *command) { if (no_args(command)) { led_task_set_state(LED_STATE_OFF); print_led(); } }
static void cmd_led_blink(const command_t *command) { if (no_args(command)) { led_task_set_state(LED_STATE_BLINK); print_led(); } }
static void cmd_led_period(const command_t *command)
{
    uint32_t period;
    if (command->argc != 1 || !parse_u32(command->argv[0], &period)) { printf("error: usage led_period <period_ms>\n"); return; }
    if (!led_task_set_period_ms(period)) { printf("error: period_ms must be greater than 0\n"); return; }
    print_led();
}
static void cmd_button(const command_t *command)
{
    if (!no_args(command)) return;
    for (unsigned i=0; i<PLATFORM_BUTTON_COUNT; ++i)
        printf("button %u: %s, presses %u\n",i+1,button_task_is_pressed((platform_button_t)i) ? "pressed" : "released",(unsigned)button_task_get_press_count((platform_button_t)i));
}
static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = 1000000;
    if (command->argc > 1 || (command->argc == 1 && !parse_u32(command->argv[0], &terms))) { printf("error: usage pi_start [terms]\n"); return; }
    if (!terms) { printf("error: terms must be greater than 0\n"); return; }
    if (!pi_task_start(terms)) { printf("error: pi is busy\n"); return; }
    printf("pi: started, %u terms\n", (unsigned)terms);
}
static void cmd_pi(const command_t *command)
{
    if (!no_args(command)) return;
    double value;
    uint64_t elapsed;
    if (pi_task_get_result(&value, &elapsed)) printf("pi: %.9f in %llu ms\n",value,(unsigned long long)elapsed);
    else if (pi_task_get_state() == PI_STATE_RUNNING) printf("pi: running\n");
    else printf("pi: not started\n");
}
static void cmd_profiling(const command_t *command)
{
    if (!no_args(command)) return;
#if PROFILING_ENABLED
    for (uint32_t id = 0; id < PROFILING_STOPWATCH_COUNT; ++id) {
        profiling_result_t r;
        if (profiling_get(id,&r)) printf("%-10s count %-10u mean %.2f us  max %u us\n",r.name,(unsigned)r.count,r.mean_us,(unsigned)r.max_us);
    }
#else
    printf("profiling is disabled in this build\n");
#endif
}
static void cmd_profiling_reset(const command_t *command)
{
    if (!no_args(command)) return;
#if PROFILING_ENABLED
    profiling_reset();
    printf("profiling reset\n");
#else
    printf("profiling is disabled in this build\n");
#endif
}
const api_command_t api_commands[] = {
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"led_enable", "turn LED on", cmd_led_enable},
    {"led_disable", "turn LED off", cmd_led_disable},
    {"led_blink", "blink LED", cmd_led_blink},
    {"led_period", "led_period <period_ms>", cmd_led_period},
    {"button", "button state and press count", cmd_button},
    {"pi_start", "pi_start [terms]", cmd_pi_start},
    {"pi", "calculation status or result", cmd_pi},
    {"profiling", "show stopwatches", cmd_profiling},
    {"profiling_reset", "reset stopwatches", cmd_profiling_reset},
};
const uint32_t api_command_count = sizeof(api_commands)/sizeof(api_commands[0]);
