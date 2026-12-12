#!/usr/bin/env python3
"""M2: the boot banner appears on UART TX at 9600 baud."""
import sys

sys.path.insert(0, "tests/sim")
from simlib import Sim, CPU_HZ  # noqa: E402

EXPECTED = "\r\nBare-metal shell on ATmega328P. Type 'help'.\r\n> "


def main():
    sim = Sim("build/shell.elf")
    events = sim.run(200)
    sim.close()
    text = Sim.tx_text(events)
    cycles = [e[2] for e in events if e[0] == "TX"]
    gaps_ms = [(b - a) * 1000 / CPU_HZ for a, b in zip(cycles, cycles[1:])]
    # 10 bits at 9615 baud = 1.040 ms; simavr reports 1.144 ms (11 bit times,
    # observed: its TX frame model adds a bit). The exact UBRR0 value is
    # asserted by the host unit test; here we only catch gross baud errors
    # (a wrong divisor would be off by 2x or more).
    timing_ok = bool(gaps_ms) and all(1.0 < g < 1.25 for g in gaps_ms)
    ok = text == EXPECTED and timing_ok
    print(f"{'PASS' if ok else 'FAIL'}  M2 banner: {text!r}, "
          f"byte gap {min(gaps_ms, default=0):.3f}-{max(gaps_ms, default=0):.3f} ms")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
