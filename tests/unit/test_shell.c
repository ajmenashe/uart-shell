/*
 * Host unit tests for src/shell.c. uart_* and gpio_* are replaced by fakes
 * defined here: input comes from a string, output is captured in a buffer.
 */
#include <string.h>

#include "test.h"
#include "../../src/gpio.h"
#include "../../src/uart.h"

static const char *in;          /* bytes the "UART" will deliver */
static char   out[1024];
static int    out_n;
static int    led;              /* -1 = never set */
static int    blink_ms = -1;    /* last gpio_blink_start argument */

uint8_t uart_getc(char *c) { if (!*in) return 0; *c = *in++; return 1; }
void uart_putc(char c) { out[out_n++] = c; out[out_n] = 0; }
void uart_puts(const char *s) { while (*s) uart_putc(*s++); }
void uart_puts_P(PGM_P s) { uart_puts(s); }
void gpio_led_set(uint8_t on) { led = on; }
void gpio_blink_start(uint16_t ms) { blink_ms = ms; }

#include "../../src/shell.c"

static void type(const char *text)
{
    in = text;
    shell_poll();
}

static void fresh(void)
{
    out_n = 0; out[0] = 0; led = -1; blink_ms = -1;
    line_len = 0; overflow = 0; last_was_cr = 0;
}

static void test_init_prints_banner_and_prompt(void)
{
    fresh();
    shell_init();
    CHECK(strstr(out, "Bare-metal shell"));
    CHECK(strstr(out, "> "));
}

static void test_led_on_and_off(void)
{
    fresh(); type("led on\r");
    CHECK(strstr(out, "LED on")); CHECK_EQ(led, 1); CHECK_EQ(blink_ms, 0);
    fresh(); type("led off\r");
    CHECK(strstr(out, "LED off")); CHECK_EQ(led, 0); CHECK_EQ(blink_ms, 0);
}

static void test_led_bad_arguments(void)
{
    const char *bad[] = { "led\r", "led maybe\r", "led on now\r", "led ON\r" };
    for (unsigned i = 0; i < 4; i++) {
        fresh(); type(bad[i]);
        CHECK(strstr(out, "error"));
        CHECK_EQ(led, -1);                 /* LED untouched */
    }
}

static void test_extra_spaces_before_argument(void)
{
    fresh(); type("led    on\r");
    CHECK(strstr(out, "LED on"));
}

static void test_unknown_command(void)
{
    fresh(); type("frobnicate\r");
    CHECK(strstr(out, "error: unknown command"));
    fresh(); type("le\r");                 /* prefix of a real command */
    CHECK(strstr(out, "error: unknown command"));
}

static void test_help_lists_every_command(void)
{
    fresh(); type("help\r");
    CHECK(strstr(out, "help")); CHECK(strstr(out, "led")); CHECK(strstr(out, "blink"));
}

static void test_input_is_echoed(void)
{
    fresh(); type("led");
    CHECK(strcmp(out, "led") == 0);
}

static void test_line_endings_cr_lf_crlf(void)
{
    fresh(); type("led on\r");   CHECK(strstr(out, "LED on"));
    fresh(); type("led on\n");   CHECK(strstr(out, "LED on"));
    fresh(); type("led on\r\n"); CHECK(strstr(out, "LED on"));
    /* the \n of a CRLF must not run an empty line (no second prompt) */
    const char *p = strstr(out, "> ");
    CHECK(p && !strstr(p + 2, "> "));
}

static void test_empty_line_only_reprompts(void)
{
    fresh(); type("\r");
    CHECK(strcmp(out, "\r\n> ") == 0);
}

static void test_31_chars_ok_32_is_too_long(void)
{
    char l31[40], l32[40];
    memset(l31, 'x', 31); strcpy(l31 + 31, "\r");
    memset(l32, 'x', 32); strcpy(l32 + 32, "\r");
    fresh(); type(l31);
    CHECK(strstr(out, "error: unknown command"));   /* accepted, then unknown */
    fresh(); type(l32);
    CHECK(strstr(out, "error: line too long"));
}

static void test_long_line_never_overruns_and_shell_recovers(void)
{
    char big[200];
    memset(big, 'x', 150); strcpy(big + 150, "\r");
    fresh(); type(big);
    CHECK(strstr(out, "error: line too long"));
    CHECK(!strstr(out, "unknown"));                 /* truncated line not run */
    fresh(); type("led on\r");
    CHECK(strstr(out, "LED on"));                   /* flag was cleared */
}

static void test_parse_uint(void)
{
    CHECK_EQ(parse_uint("0"), 0);
    CHECK_EQ(parse_uint("10"), 10);
    CHECK_EQ(parse_uint("0200"), 200);
    CHECK_EQ(parse_uint("10000"), 10000);
    CHECK_EQ(parse_uint("99999999999999"), 100000);   /* saturates, no wrap */
    CHECK_EQ(parse_uint("65546"), 65546);             /* would be 10 if it wrapped at 16 bits */
    CHECK_EQ(parse_uint(""), -1);
    CHECK_EQ(parse_uint("abc"), -1);
    CHECK_EQ(parse_uint("12a"), -1);
    CHECK_EQ(parse_uint("-5"), -1);
    CHECK_EQ(parse_uint("+5"), -1);
    CHECK_EQ(parse_uint("1 2"), -1);
}

static void test_blink_valid_values(void)
{
    fresh(); type("blink 200\r");
    CHECK(strstr(out, "blink 200 ms")); CHECK_EQ(blink_ms, 200);
    fresh(); type("blink 10\r");
    CHECK(strstr(out, "blink 10 ms"));  CHECK_EQ(blink_ms, 10);
    fresh(); type("blink 10000\r");
    CHECK(strstr(out, "blink 10000 ms")); CHECK_EQ(blink_ms, 10000);
}

static void test_blink_zero_stops(void)
{
    fresh(); type("blink 0\r");
    CHECK(strstr(out, "blink")); CHECK_EQ(blink_ms, 0);
}

static void test_blink_rejects_bad_values_without_touching_blink(void)
{
    const char *bad[] = { "blink\r", "blink abc\r", "blink 5\r", "blink 9\r",
                          "blink 10001\r", "blink 65546\r", "blink -1\r",
                          "blink 2 0\r" };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        fresh(); type(bad[i]);
        CHECK(strstr(out, "error"));
        CHECK_EQ(blink_ms, -1);            /* gpio_blink_start never called */
    }
}

int main(void)
{
    RUN(test_init_prints_banner_and_prompt);
    RUN(test_led_on_and_off);
    RUN(test_led_bad_arguments);
    RUN(test_extra_spaces_before_argument);
    RUN(test_unknown_command);
    RUN(test_help_lists_every_command);
    RUN(test_input_is_echoed);
    RUN(test_line_endings_cr_lf_crlf);
    RUN(test_empty_line_only_reprompts);
    RUN(test_31_chars_ok_32_is_too_long);
    RUN(test_long_line_never_overruns_and_shell_recovers);
    RUN(test_parse_uint);
    RUN(test_blink_valid_values);
    RUN(test_blink_zero_stops);
    RUN(test_blink_rejects_bad_values_without_touching_blink);
    TEST_REPORT();
}
