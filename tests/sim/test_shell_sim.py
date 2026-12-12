#!/usr/bin/env python3
"""M3: type commands into the real firmware in simavr and check the replies.

Same expectations as tests/test_shell.py (the Wokwi/real-board test), minus
the blink cases which arrive in M4.
"""
import sys

sys.path.insert(0, "tests/sim")
from simlib import Sim  # noqa: E402

# (text typed, text that must appear in the reply)
CASES = [
    ("help", "blink"),
    ("help", "led"),
    ("led on", "LED on"),
    ("led off", "LED off"),
    ("led maybe", "error"),
    ("led", "error"),
    ("frobnicate", "error: unknown command"),
    ("x" * 60, "error: line too long"),
    ("led on", "LED on"),   # shell still usable after the long line
]


def main():
    sim = Sim("build/shell.elf")
    sim.run(100)                     # boot banner
    failed = 0
    for cmd, expected in CASES:
        reply = Sim.tx_text(sim.send(cmd + "\r"))
        ok = expected in reply and reply.endswith("> ")
        failed += not ok
        label = cmd if len(cmd) <= 20 else cmd[:17] + "..."
        print(f"{'PASS' if ok else 'FAIL'}  {label!r:24} expected {expected!r}")
        if not ok:
            print(f"      got {reply!r}")

    # LED really changes: PB5 high after "led on", low after "led off"
    sim.send("led off\r")            # known starting state
    on = Sim.pin_levels(sim.send("led on\r"))
    off = Sim.pin_levels(sim.send("led off\r"))
    pin_ok = bool(on) and on[-1][1] == 1 and bool(off) and off[-1][1] == 0
    failed += not pin_ok
    print(f"{'PASS' if pin_ok else 'FAIL'}  PB5 follows led on/off")

    # CRLF is one Enter, not two
    crlf = Sim.tx_text(sim.send("led on\r\n"))
    crlf_ok = crlf.count("> ") == 1
    failed += not crlf_ok
    print(f"{'PASS' if crlf_ok else 'FAIL'}  CRLF counts as one Enter")

    sim.close()
    total = len(CASES) + 2
    print(f"\n{total - failed}/{total} passed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
