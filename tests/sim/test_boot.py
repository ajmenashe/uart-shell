#!/usr/bin/env python3
"""Smoke test: the firmware boots in simavr and survives 50 ms."""
import sys

sys.path.insert(0, "tests/sim")
from simlib import Sim  # noqa: E402


def main():
    sim = Sim("build/shell.elf")
    sim.run(50)
    sim.close()
    print("PASS  boot: 50 ms simulated without a crash")


if __name__ == "__main__":
    main()
