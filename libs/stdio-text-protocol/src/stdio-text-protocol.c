#include "stdio-text-protocol/stdio-text-protocol.h"
#include <stdio.h>
#include <stddef.h>
#include "pico/stdlib.h"
static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t length;
static bool truncated;
static command_t command;
void stdio_text_protocol_init(void)
{
    length = 0;
    truncated = false;
}
static const command_t *parse_line(void)
{
    command = (command_t){0};
    command.truncated = truncated;
    line[length] = '\0';
    char *p = line;
    while (*p) {
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p) break;
        char *word = p;
        while (*p && *p != ' ' && *p != '\t') ++p;
        if (*p) *p++ = '\0';
        if (!command.name) command.name = word;
        else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS) command.argv[command.argc++] = word;
        else command.truncated = true;
    }
    length = 0;
    truncated = false;
    return command.name || command.truncated ? &command : NULL;
}
const command_t *stdio_text_protocol_handle(void)
{
    int symbol = getchar_timeout_us(0);
    if (symbol == PICO_ERROR_TIMEOUT) return NULL;
    if (symbol == '\r' || symbol == '\n') {
        if (!length && !truncated) return NULL;
        putchar('\n');
        return parse_line();
    }
    if (symbol == 0x08 || symbol == 0x7f) {
        if (length && !truncated) { --length; printf("\b \b"); }
        return NULL;
    }
    if ((symbol >= 32 && symbol <= 126) || symbol == '\t') {
        if (length + 1 < STDIO_TEXT_PROTOCOL_LINE_SIZE && !truncated) {
            line[length++] = (char)symbol;
            putchar(symbol);
        } else truncated = true;
    }
    return NULL;
}
