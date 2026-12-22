"""Build original, deterministic mechanical menu cues; 44.1 kHz mono s16le."""
import math
import random
import struct
from pathlib import Path

RATE = 44100
OUT = Path(__file__).resolve().parents[1] / "Content/Runtime/Menu"
RNG = random.Random(37)
for name, hz, duration in (("Focus", 130, .16), ("Back", 95, .22),
                           ("Open", 160, .24), ("Start", 70, .36)):
    dry = []
    for i in range(int(RATE * duration)):
        t = i / RATE
        dry.append(.55 * math.sin(2 * math.pi * hz * t) * math.exp(-t * 22)
                   + .18 * math.sin(2 * math.pi * hz * 3.1 * t) * math.exp(-t * 38)
                   + .27 * RNG.uniform(-1, 1) * math.exp(-t * 95))
    data = bytearray()
    for i, x in enumerate(dry):
        for delay, gain in ((1600, .24), (3200, .12)):
            if i >= delay:
                x += dry[i - delay] * gain
        # A short taper avoids a discontinuity at the end of the reflection.
        x *= min(1., (len(dry) - i - 1) / (RATE * .018))
        data.extend(struct.pack("<h", int(math.tanh(x * 1.6) * 27000)))
    (OUT / f"{name}.pcm").write_bytes(data)
    print(f"{name}: {len(data)} bytes")
