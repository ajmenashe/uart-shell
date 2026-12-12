#!/usr/bin/env python3
"""M4: blink <ms> in the real firmware, timed in simulated CPU cycles."""
import sys

sys.path.insert(0, "tests/sim")
from simlib import Sim, CPU_HZ  # noqa: E402


def edges_after(events, t0):
    return [(c, lvl) for c, lvl in Sim.pin_levels(events) if c > t0]


def check(name, ok, detail=""):
    print(f"{'PASS' if ok else 'FAIL'}  {name} {detail}")
    return ok


class Tracked:
    """Wraps Sim and remembers the PB5 level across every call."""

    def __init__(self, sim):
        self.sim = sim
        self.level = None

    def _note(self, events):
        for _, lvl in Sim.pin_levels(events):
            self.level = lvl
        return events

    def run(self, ms):
        return self._note(self.sim.run(ms))

    def send(self, text):
        return self._note(self.sim.send(text))


def main():
    raw = Sim("build/shell.elf")
    sim = Tracked(raw)
    sim.run(100)
    results = []

    # blink 200: reply, then PB5 toggles every 200 ms
    sim.send("led off\r")
    reply = Sim.tx_text(sim.send("blink 200\r"))
    results.append(check("blink 200 reply", "blink 200 ms" in reply, repr(reply)))
    events = sim.run(2000)
    edges = edges_after(events, 0)
    gaps = [(b[0] - a[0]) * 1000 / CPU_HZ for a, b in zip(edges, edges[1:])]
    mean = sum(gaps) / len(gaps) if gaps else 0
    results.append(check("period 200 ms", len(gaps) >= 8 and abs(mean - 200) < 0.5
                         and all(abs(g - 200) < 3 for g in gaps),
                         f"{len(edges)} edges, mean {mean:.3f} ms, "
                         f"min {min(gaps, default=0):.3f}, max {max(gaps, default=0):.3f}"))
    results.append(check("levels alternate",
                         all(a[1] != b[1] for a, b in zip(edges, edges[1:]))))

    # led off while blinking: stops, LED low, stays low
    sim.send("led off\r")
    later = sim.run(1000)
    results.append(check("led off stops blink", sim.level == 0 and not Sim.pin_levels(later)))

    # led on while blinking: stops, LED high, stays high
    sim.send("blink 100\r")
    sim.run(500)
    sim.send("led on\r")
    later = sim.run(1000)
    results.append(check("led on stops blink", sim.level == 1 and not Sim.pin_levels(later)))

    # blink 0 stops
    sim.send("blink 100\r")
    sim.run(500)
    reply = Sim.tx_text(sim.send("blink 0\r"))
    later = sim.run(1000)
    results.append(check("blink 0 stops", "blink" in reply and not Sim.pin_levels(later)))

    # bad arguments: error reply, blinking state unchanged (not blinking)
    for cmd in ("blink 5", "blink abc", "blink", "blink 10001", "blink -1"):
        reply = Sim.tx_text(sim.send(cmd + "\r"))
        later = sim.run(500)
        results.append(check(f"{cmd!r} -> error", "error" in reply and not Sim.pin_levels(later)))

    # shell keeps working while blinking
    sim.send("blink 50\r")
    reply = Sim.tx_text(sim.send("help\r"))
    results.append(check("help while blinking", "blink" in reply and "led" in reply))

    raw.close()
    failed = results.count(False)
    print(f"\n{len(results) - failed}/{len(results)} passed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
