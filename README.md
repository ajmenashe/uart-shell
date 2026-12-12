# uart-shell

A tiny command shell for the ATmega328P (Arduino Uno), written in C
with no operating system and no Arduino library.

![Demo](docs/demo.gif)

## How it works

The main loop does two things, over and over: it handles any typed
characters, and it toggles the LED if a blink is due.

Two interrupts feed it, and each only stores data:

- **Serial input:** each received byte goes into a 32-byte ring buffer.
- **Timer:** Timer0 adds 1 to a counter every millisecond.

The shell reads bytes from the buffer and collects them into a line. On
Enter, it looks up the first word in a command table. Blinking compares
the millisecond counter with the time of the last toggle instead of
pausing, so the shell keeps responding.

| File | What it does |
|---|---|
| `src/main.c` | Setup and main loop |
| `src/uart.c` | Serial driver and receive interrupt |
| `src/ringbuf.c` | Ring buffer for received bytes |
| `src/shell.c` | Line input and commands |
| `src/timer.c` | 1 ms timer |
| `src/gpio.c` | LED control and blinking |

## Commands

| Command | What it does |
|---|---|
| `help` | List the commands |
| `led on` / `led off` | Turn the LED on or off |
| `blink <ms>` | Toggle the LED every `<ms>` milliseconds (10 to 10000) |
| `blink 0` | Stop blinking |

## Build and run

```bash
brew tap osx-cross/avr && brew install avr-gcc
```

```bash
make
```

Simulator: open the folder in VS Code with the Wokwi extension and run
"Wokwi: Start Simulator". The serial settings are 9600 baud, 8N1.

Real board (not yet tried): `make flash PORT=/dev/cu.usbmodemXXXX`

## Testing

Unit tests for the firmware logic, run on your computer with fake registers:

```bash
make test-unit
```

End-to-end tests that run the real firmware in the simavr simulator:

```bash
brew install simavr
```

```bash
make test-sim
```

Both run in CI on every pull request and every push to `main`.

There is also a script that types commands into a running Wokwi simulator:

```bash
python3 -m venv .venv && .venv/bin/pip install -r tests/requirements.txt
```

```bash
.venv/bin/python tests/test_shell.py
```

## Memory use

| Memory | Used | Available on the ATmega328P |
|---|---|---|
| Flash | 2074 bytes | 32 KB |
| RAM (static) | 80 bytes | 2 KB |

## How I used AI tools
Built with Claude Code as a pair programmer and tutor. I made logic decisions, Claude
wrote the code, and I manually went over it. I required tests for each feature, decided
what they cover, and manually verified the test results on Ubuntu, CI and Wokwi.
