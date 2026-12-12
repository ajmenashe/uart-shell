/*
 * simrun.c - headless simavr driver for end-to-end tests.
 *
 * Loads an ATmega328P ELF at 16 MHz and is driven line by line on stdin:
 *   run <ms>      advance simulated time by <ms> milliseconds
 *   rx <hex...>   send bytes to the UART (paced at 9600 baud, 10 bits each)
 *   quit
 * Events are printed on stdout, stamped with the CPU cycle count:
 *   TX <byte-hex> <cycle>       UART0 transmitted a byte
 *   PIN B5 <0|1> <cycle>        PB5 changed level
 *   OK <cycle>                  the command finished
 * Time is simulated, so tests are deterministic and do not depend on wall
 * clock speed.
 */
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/avr_ioport.h>
#include <simavr/avr_uart.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CPU_HZ        16000000UL
#define CYCLES_PER_MS (CPU_HZ / 1000)
#define BYTE_CYCLES   (CPU_HZ / 9600 * 10 + 200)   /* one 8N1 frame + margin */

static avr_t *avr;

static void on_tx(avr_irq_t *irq, uint32_t value, void *param)
{
    (void)irq; (void)param;
    printf("TX %02x %llu\n", value & 0xff, (unsigned long long)avr->cycle);
    fflush(stdout);
}

static void on_pb5(avr_irq_t *irq, uint32_t value, void *param)
{
    (void)irq; (void)param;
    printf("PIN B5 %u %llu\n", value & 1, (unsigned long long)avr->cycle);
    fflush(stdout);
}

static int run_until(avr_cycle_count_t target)
{
    while (avr->cycle < target) {
        int state = avr_run(avr);
        if (state == cpu_Done || state == cpu_Crashed) {
            return -1;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    elf_firmware_t fw;
    char buf[4096];

    if (argc != 2) {
        fprintf(stderr, "usage: %s firmware.elf\n", argv[0]);
        return 2;
    }
    memset(&fw, 0, sizeof fw);
    if (elf_read_firmware(argv[1], &fw) != 0) {
        fprintf(stderr, "cannot read %s\n", argv[1]);
        return 2;
    }
    strcpy(fw.mmcu, "atmega328p");
    fw.frequency = CPU_HZ;

    avr = avr_make_mcu_by_name("atmega328p");
    if (!avr) {
        fprintf(stderr, "no atmega328p model\n");
        return 2;
    }
    avr_init(avr);
    avr_load_firmware(avr, &fw);
    avr->log = LOG_ERROR;

    avr_irq_register_notify(
        avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_OUTPUT),
        on_tx, NULL);
    avr_irq_register_notify(
        avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 5),
        on_pb5, NULL);
    avr_irq_t *rx = avr_io_getirq(avr, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_INPUT);

    while (fgets(buf, sizeof buf, stdin)) {
        if (strncmp(buf, "run ", 4) == 0) {
            long ms = strtol(buf + 4, NULL, 10);
            if (run_until(avr->cycle + (avr_cycle_count_t)ms * CYCLES_PER_MS)) {
                printf("CRASH %llu\n", (unsigned long long)avr->cycle);
                return 1;
            }
        } else if (strncmp(buf, "rx ", 3) == 0) {
            for (char *p = buf + 3; p[0] && p[1] && p[0] != '\n'; p += 2) {
                char hex[3] = { p[0], p[1], 0 };
                avr_raise_irq(rx, (uint32_t)strtol(hex, NULL, 16));
                if (run_until(avr->cycle + BYTE_CYCLES)) {
                    printf("CRASH %llu\n", (unsigned long long)avr->cycle);
                    return 1;
                }
            }
        } else if (strncmp(buf, "quit", 4) == 0) {
            break;
        } else {
            printf("ERR unknown command\n");
        }
        printf("OK %llu\n", (unsigned long long)avr->cycle);
        fflush(stdout);
    }
    return 0;
}
