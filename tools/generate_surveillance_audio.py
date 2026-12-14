"""Original synthesized surveillance and encounter cues. No licensed samples."""
import math
import random
import struct
import wave
from pathlib import Path

RATE = 48000
OUT = Path(__file__).resolve().parents[1] / "build" / "feedback_wav"
CUES = {
    "camera_warn": (0.32, [(0.00, 0.11, 730, 850, .8), (.14, .14, 970, 1060, .7)], .035),
    "camera_alarm": (.83, [(0, .22, 440, 760, .85), (.25,.22,760,520,.8), (.50,.27,520,850,.75)], .06),
    "camera_jam": (.67, [(0,.2,1300,280,.7),(.24,.35,410,95,.38)], .32),
    "boss_aim": (.76, [(0,.18,130,160,.6),(.22,.46,220,410,.7)], .045),
    "boss_strike": (.42, [(0,.16,110,48,.8),(.02,.25,310,64,.28)], .55),
    "boss_wide_aim": (1.15, [(0,.25,105,150,.65),(.31,.30,160,240,.55),(.67,.43,240,460,.8)], .06),
    "boss_wide_strike": (.52, [(0,.20,90,44,.9),(.10,.32,260,60,.38)], .45),
    "boss_search": (.42, [(0,.10,260,190,.35),(.17,.18,310,240,.28)], .10),
    "boss_reposition": (.32, [(0,.11,100,65,.4),(.17,.12,110,70,.35)], .24),
    "boss_hit": (.24, [(0,.16,160,70,.6)], .38),
    "boss_defeat": (.78, [(0,.26,135,77,.6),(.28,.4,100,52,.5)], .18),
    "boss_recover": (.43, [(0,.15,380,490,.55),(.17,.20,520,700,.5)], .04),
}
def tone(t, start, length, low, high, weight):
    u = t-start
    if not 0 <= u < length:
        return 0.0
    attack = min(1., u / .012)
    release = min(1., (length-u) / .055)
    phase = 2*math.pi*(low*u + (high-low)*u*u/(2*length))
    return weight*attack*release*(.78*math.sin(phase)+.15*math.sin(2*phase)+.07*math.sin(3*phase))
def build():
    OUT.mkdir(parents=True, exist_ok=True)
    for name,(duration,tones,noise) in CUES.items():
        rng = random.Random(name)
        signal = []
        previous = 0.
        for i in range(round(duration*RATE)):
            t = i/RATE
            raw = rng.uniform(-1,1)
            previous = .76*previous+.24*raw
            env = min(1.,t/.006)*max(0.,1-t/duration)**1.7
            signal.append(sum(tone(t,*spec) for spec in tones) + noise*env*(raw-previous))
        peak = max(1e-8, max(abs(v) for v in signal))
        with wave.open(str(OUT/(name+".wav")), "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
            w.writeframes(struct.pack("<"+"h"*len(signal), *(round(v/peak*24500) for v in signal)))
        print(name, len(signal), "samples")
if __name__ == "__main__":
    build()
