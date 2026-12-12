# uart-shell

A tiny command shell for the ATmega328P (Arduino Uno), written in C
with no operating system and no Arduino library.

![Demo](docs/demo.gif)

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
