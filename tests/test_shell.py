#!/usr/bin/env python3
"""Regression tests for the UART shell.

Wokwi (VS Code, simulator running):  python3 tests/test_shell.py
Real Uno:                            python3 tests/test_shell.py /dev/cu.usbmodem1101
"""
import sys
import time

import serial

DEFAULT_URL = "rfc2217://localhost:4000"  # matches wokwi.toml
PROMPT = b"> "

# (command sent, text that must appear in the reply)
CASES = [
    ("help", "blink"),
    ("led on", "LED on"),
    ("led off", "LED off"),
    ("led maybe", "error"),
    ("blink 200", "blink"),
    ("blink 0", "blink"),
    ("blink 5", "error"),
    ("blink abc", "error"),
    ("blink", "error"),
    ("frobnicate", "error: unknown command"),
    ("x" * 60, "error: line too long"),
    ("help", "led"),  # shell still usable after the errors above
]


def open_port(target):
    if "://" in target:
        return serial.serial_for_url(target, baudrate=9600, timeout=2)
    port = serial.Serial(target, 9600, timeout=2)
    time.sleep(2)  # a real Uno resets when the port opens
    return port


def send(port, cmd):
    port.reset_input_buffer()
    port.write(cmd.encode() + b"\r")
    return port.read_until(PROMPT).decode(errors="replace")


def main():
    target = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_URL
    port = open_port(target)
    port.read_until(PROMPT)  # boot banner

    failed = 0
    for cmd, expected in CASES:
        reply = send(port, cmd)
        ok = expected in reply
        failed += not ok
        label = cmd if len(cmd) <= 20 else cmd[:17] + "..."
        print(f"{'PASS' if ok else 'FAIL'}  {label!r:24} expected {expected!r}")
        if not ok:
            print(f"      got {reply!r}")

    send(port, "blink 0")
    total = len(CASES)
    print(f"\n{total - failed}/{total} passed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
