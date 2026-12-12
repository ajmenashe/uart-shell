/*
 * shell.c - line collection, command table and handlers.
 *
 * Commands: help, led on, led off, blink <ms> (10-10000, 0 = stop).
 * All text lives in flash (PSTR / PROGMEM) so it does not use RAM.
 */
#include <avr/pgmspace.h>
#include <stdint.h>
#include <string.h>

#include "gpio.h"
#include "shell.h"
#include "uart.h"

static char    line[SHELL_LINE_MAX];
static uint8_t line_len;
static uint8_t overflow;    /* 1 = line was too long; rest is discarded   */
static uint8_t last_was_cr; /* 1 = previous byte was '\r' (skip a '\n')   */

/* ---- command handlers --------------------------------------------- */

static void cmd_help(const char *arg);
static void cmd_led(const char *arg);
static void cmd_blink(const char *arg);

typedef struct {
    const char *name;               /* points into flash */
    void (*handler)(const char *arg);
    const char *help;               /* points into flash */
} command_t;

static const char name_help[]  PROGMEM = "help";
static const char name_led[]   PROGMEM = "led";
static const char name_blink[] PROGMEM = "blink";
static const char help_help[]  PROGMEM = "help - list commands";
static const char help_led[]   PROGMEM = "led on|off - set the LED";
static const char help_blink[] PROGMEM = "blink <ms> - toggle every ms (10-10000, 0 stops)";

/* The table itself is in RAM (3 entries); the strings it points to are in flash. */
static const command_t commands[] = {
    { name_help,  cmd_help,  help_help  },
    { name_led,   cmd_led,   help_led   },
    { name_blink, cmd_blink, help_blink },
};
#define N_COMMANDS (sizeof commands / sizeof commands[0])

static void cmd_help(const char *arg)
{
    (void)arg;
    for (uint8_t i = 0; i < N_COMMANDS; i++) {
        if (i) {
            uart_puts_P(PSTR("\r\n"));
        }
        uart_puts_P(commands[i].help);
    }
}

static void cmd_led(const char *arg)
{
    if (strcmp_P(arg, PSTR("on")) == 0) {
        gpio_blink_start(0);            /* a fixed state cancels blinking */
        gpio_led_set(1);
        uart_puts_P(PSTR("LED on"));
    } else if (strcmp_P(arg, PSTR("off")) == 0) {
        gpio_blink_start(0);
        gpio_led_set(0);
        uart_puts_P(PSTR("LED off"));
    } else {
        uart_puts_P(PSTR("error: usage: led on|off"));
    }
}

/* Parse a non-empty string of decimal digits. Returns the value, saturating
 * at 100000 (anything that large is out of range anyway), or -1 if the string
 * is empty or has any non-digit. Own loop: no strtol/atoi, no sign, no spaces. */
static int32_t parse_uint(const char *s)
{
    uint32_t v = 0;

    if (*s == '\0') {
        return -1;
    }
    for (; *s; s++) {
        if (*s < '0' || *s > '9') {
            return -1;
        }
        if (v < 100000UL) {
            v = v * 10 + (uint8_t)(*s - '0');
        }
    }
    return (int32_t)(v < 100000UL ? v : 100000UL);
}

static void put_uint(uint16_t v)
{
    char digits[5];
    uint8_t n = 0;

    do {
        digits[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n) {
        uart_putc(digits[--n]);
    }
}

static void cmd_blink(const char *arg)
{
    int32_t ms = parse_uint(arg);

    if (ms == 0) {
        gpio_blink_start(0);
        uart_puts_P(PSTR("blink stopped"));
    } else if (ms >= 10 && ms <= 10000) {
        gpio_blink_start((uint16_t)ms);
        uart_puts_P(PSTR("blink "));
        put_uint((uint16_t)ms);
        uart_puts_P(PSTR(" ms"));
    } else {
        uart_puts_P(PSTR("error: blink <ms> needs 10-10000, or 0 to stop"));
    }
}

/* ---- line handling ------------------------------------------------ */

static void prompt(void)
{
    uart_puts_P(PSTR("\r\n> "));
}

static void run_line(void)
{
    char *cmd = line;
    char *arg = line + line_len;       /* default: empty string at the end */

    /* Split "led on" into "led" and "on": overwrite the first space with
     * a terminator, then skip any extra spaces before the argument. */
    for (char *p = line; *p; p++) {
        if (*p == ' ') {
            *p = '\0';
            arg = p + 1;
            while (*arg == ' ') {
                arg++;
            }
            break;
        }
    }

    for (uint8_t i = 0; i < N_COMMANDS; i++) {
        if (strcmp_P(cmd, commands[i].name) == 0) {
            commands[i].handler(arg);
            return;
        }
    }
    uart_puts_P(PSTR("error: unknown command"));
}

void shell_init(void)
{
    uart_puts_P(PSTR("\r\nBare-metal shell on ATmega328P. Type 'help'."));
    prompt();
}

void shell_poll(void)
{
    char c;

    while (uart_getc(&c)) {
        if (c == '\n' && last_was_cr) {  /* second half of "\r\n": ignore */
            last_was_cr = 0;
            continue;
        }
        last_was_cr = (c == '\r');

        if (c == '\r' || c == '\n') {
            if (overflow) {
                uart_puts_P(PSTR("\r\nerror: line too long"));
                prompt();
            } else if (line_len == 0) {
                prompt();               /* empty line: just a new prompt */
            } else {
                line[line_len] = '\0';
                uart_puts_P(PSTR("\r\n"));
                run_line();
                prompt();
            }
            line_len = 0;
            overflow = 0;
        } else if (overflow) {
            /* discard until Enter */
        } else if (line_len < SHELL_LINE_MAX - 1) {
            uart_putc(c);               /* echo */
            line[line_len++] = c;
        } else {
            overflow = 1;               /* never write past line[] */
        }
    }
}
