/* Host stand-in for <avr/pgmspace.h>: flash and RAM are the same memory. */
#ifndef STUB_AVR_PGMSPACE_H
#define STUB_AVR_PGMSPACE_H

#include <stdint.h>
#include <string.h>

#define PROGMEM
#define PSTR(s) (s)
typedef const char *PGM_P;
#define pgm_read_byte(addr) (*(const uint8_t *)(addr))
#define strcmp_P strcmp

#endif
