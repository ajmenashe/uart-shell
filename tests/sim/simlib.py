"""Python wrapper around build/simrun (the simavr driver).

    sim = Sim("build/shell.elf")
    events = sim.run(10)            # simulate 10 ms, returns the events seen
    events = sim.send("led on\r")   # type text, paced at 9600 baud
    sim.tx_text(events)             # bytes the firmware transmitted, as text

Events are tuples: ("TX", byte, cycle) and ("PIN", "B5", level, cycle).
"""
import subprocess

CPU_HZ = 16_000_000


class Sim:
    def __init__(self, elf, simrun="build/simrun"):
        self.proc = subprocess.Popen(
            [simrun, elf], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            text=True, bufsize=1)
        self.cycle = 0

    def _command(self, line):
        self.proc.stdin.write(line + "\n")
        self.proc.stdin.flush()
        events = []
        while True:
            out = self.proc.stdout.readline()
            if not out:
                raise RuntimeError("simrun exited: " + line)
            f = out.split()
            if f[0] == "OK":
                self.cycle = int(f[1])
                return events
            if f[0] == "TX":
                events.append(("TX", int(f[1], 16), int(f[2])))
            elif f[0] == "PIN":
                events.append(("PIN", f[1], int(f[2]), int(f[3])))
            elif f[0] in ("ERR", "CRASH"):
                raise RuntimeError("simrun: " + out.strip())
            # anything else is simavr's own chatter (e.g. "Loaded ..."): ignore

    def run(self, ms):
        return self._command(f"run {ms}")

    def send(self, text, quiet_ms=10, max_ms=3000):
        """Type text, then simulate until TX has been silent for quiet_ms."""
        events = self._command("rx " + text.encode().hex())
        waited = 0
        while waited < max_ms:
            more = self.run(quiet_ms)
            events += more
            waited += quiet_ms
            if not any(e[0] == "TX" for e in more):
                break
        return events

    @staticmethod
    def tx_text(events):
        return bytes(e[1] for e in events if e[0] == "TX").decode(errors="replace")

    @staticmethod
    def pin_levels(events, name="B5"):
        return [(e[3], e[2]) for e in events if e[0] == "PIN" and e[1] == name]

    def close(self):
        try:
            self.proc.stdin.write("quit\n")
            self.proc.stdin.flush()
        except BrokenPipeError:
            pass
        self.proc.wait(timeout=5)
