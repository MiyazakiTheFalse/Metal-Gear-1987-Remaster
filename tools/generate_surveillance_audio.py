"""Original synthesized surveillance and encounter cues. No licensed samples."""
import argparse
import math
import random
import struct
import wave
from pathlib import Path

RATE = 48000
OUT = Path(__file__).resolve().parents[1] / "build" / "feedback_wav"
CUES = {
    # Original brief acquisition punctuation, separate from menu/denial/rescue.
    "item_acquired": (.46, [(0,.12,390,470,.30),(.13,.12,510,570,.32),(.26,.17,690,710,.22)], .018),
    "radio_incoming": (.52, [(0,.12,610,680,.42),(.19,.12,610,680,.40),(.36,.12,760,700,.28)], .025),
    # Original 16-second title study: low pedal, restrained interval changes,
    # a spare upper motif and deliberate silence at the loop seam.
    "title_theme": (16., [
        (.08,3.7,55,55,.25),(.16,3.45,82.41,82.41,.11),
        (4.08,3.7,49,49,.25),(4.25,3.35,73.42,73.42,.11),
        (8.08,3.7,55,55,.25),(8.25,3.35,87.31,87.31,.10),
        (12.08,3.45,41.20,41.20,.25),(12.25,3.15,61.74,61.74,.12),
        (1.10,.65,164.81,164.81,.13),(2.10,.85,146.83,146.83,.10),
        (5.10,.65,155.56,155.56,.11),(6.10,.80,130.81,130.81,.10),
        (9.10,.65,164.81,164.81,.13),(10.10,.9,174.61,174.61,.10),
        (13.10,.85,123.47,123.47,.11),(14.20,.9,110,110,.08)
    ], .015),
    # Original sparse score accents; quiet gain is assigned in runtime.
    "score_caution": (1.2, [(0,.66,112,108,.34),(.63,.48,156,148,.18)], .04),
    "score_alert": (1.6, [(0,.36,89,92,.42),(.48,.38,114,108,.34),(.98,.48,89,79,.27)], .08),
    "score_search": (1.45, [(0,.61,98,86,.32),(.74,.58,76,72,.19)], .05),
    "score_relief": (1.35, [(0,.70,102,114,.27),(.55,.70,153,144,.19)], .025),
    "step_metal": (.18, [(0,.10,260,160,.30),(0,.14,910,860,.22)], .48),
    "step_wood": (.15, [(0,.10,190,100,.35)], .24),
    "step_concrete": (.15, [(0,.09,125,70,.34)], .39),
    "water_splash": (.32, [(0,.15,220,90,.12),(.04,.22,720,310,.09)], .85),
    "water_soft": (.21, [(0,.12,150,65,.10)], .62),
    "game_over": (.95, [(0,.42,240,148,.30),(.34,.52,115,78,.36)], .12),
    "denied": (.20, [(0,.18,380,230,.65)], .02),
    "select": (.19, [(0,.15,440,660,.5)], .015),
    "menu": (.10, [(0,.08,520,600,.35)], .015),
    "breach": (.63, [(0,.35,95,45,.85),(.10,.45,210,60,.30)], .65),
    "rescue": (.62, [(0,.25,330,440,.5),(.29,.30,495,660,.5)], .03),
    "pack_inspect": (.18, [(0,.10,280,210,.08)], .36),
    "optics_use": (.23, [(0,.07,540,410,.25),(.10,.08,330,270,.18)], .13),
    "box_rustle": (.26, [(0,.18,340,160,.12)], .65),
    "utility_warning": (.42, [(0,.15,420,570,.35),(.19,.16,570,420,.32)], .14),
    "utility_shock": (.28, [(0,.20,120,85,.35)], .64),
    "social_check": (.36, [(0,.12,410,470,.25),(.18,.12,560,620,.20)], .10),
    "dog_warning": (.52, [(0,.17,190,310,.45),(.24,.19,220,130,.35)], .55),
    "dog_lunge": (.27, [(0,.19,125,65,.50)], .42),
    "guard_rest": (.65, [(0,.45,85,67,.10)], .12),
    "guard_wake": (.27, [(0,.19,145,240,.30)], .23),
    "body_discovery": (.40, [(0,.14,280,420,.40),(.18,.17,420,280,.32)], .08),
    "radio_prepare": (.31, [(0,.12,780,620,.27)], .27),
    "mercenary_signal": (.34, [(0,.10,520,650,.42),(.15,.12,650,510,.36)], .05),
    "quiet_shot": (.16, [(0,.09,440,210,.35)], .32),
    "handgun_fire": (.18, [(0,.12,180,75,.55)], .66),
    "smg_fire": (.14, [(0,.09,310,110,.48)], .78),
    "stun": (.29, [(0,.24,1100,160,.55)], .35),
    "impact": (.24, [(0,.16,115,50,.7)], .36),
    "whoosh": (.24, [(0,.16,200,100,.2)], .43),
    "hurt": (.34, [(0,.25,150,90,.45)], .18),
    "knock_metal": (.38, [(0,.33,1080,1010,.5),(0,.24,1700,1640,.25)], .36),
    "knock_wood": (.20, [(0,.15,260,150,.52)], .31),
    "knock_concrete": (.19, [(0,.14,150,85,.6)], .40),
    # Relay click, light gearbox spin and short winding-down overtone.
    "camera_servo": (.265, [(0,.045,960,535,.19), (.015,.16,155,275,.25),
                             (.024,.16,318,550,.09), (.165,.095,275,100,.17)], .18),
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
    "roof_exhaust": (.65, [(0,.48,210,125,.18)], .65),
    "roof_wind": (.72, [(0,.56,105,160,.12)], .72),
    "roof_creak": (.54, [(0,.25,115,80,.36),(.27,.20,220,130,.23)], .22),
    "hind_warning": (.65, [(0,.20,155,235,.28),(.30,.25,190,260,.30)], .20),
    "hind_pass": (.82, [(0,.57,110,80,.22)], .55),
    "hind_recover": (.42, [(0,.28,170,105,.22)], .22),
    "works_double": (.9, [(0,.28,238,230,.48),(.41,.28,238,230,.48),(0,.82,72,91,.18)], .04),
    "works_reverse": (1.15, [(0,.82,370,216,.34),(0,1.12,86,66,.22)], .08),
    "works_motor": (3.8, [(0,3.8,55,83,.46),(0,3.8,111,165,.2)] +
                    [(i*.14,.125,155,70,.27) for i in range(26)], .28),
    "works_stop": (.75, [(0,.65,106,42,.51),(.19,.17,680,225,.23),(.37,.16,310,168,.2)], .62),
    "tank_warning": (.72, [(0,.27,95,155,.4),(.36,.25,155,190,.32)], .25),
    "tank_motion": (.85, [(0,.64,80,125,.27)], .62),
    "tank_settle": (.4, [(0,.25,120,65,.24)], .16),
    "tank_credit": (.38, [(0,.12,310,180,.32),(.18,.14,210,105,.25)], .15),
    "desert_survey": (.22, [(0,.07,580,720,.25),(.11,.07,580,720,.22)], .05),
    "specialist_confirm": (.32, [(0,.10,430,560,.25),(.15,.13,620,780,.24)], .04),
    "kid_pressure": (.80, [(0,.18,195,290,.4),(.28,.33,350,560,.6)], .20),
    "kid_aim": (.75, [(0,.18,205,185,.55),(.22,.44,280,490,.70)], .14),
    "kid_burst": (.18, [(0,.13,155,68,.8),(0,.09,420,190,.35)], .75),
    "kid_reload": (.64, [(0,.10,960,720,.35),(.20,.11,560,760,.48),(.44,.12,820,520,.5)], .19),
    "kid_defeat": (.80, [(0,.24,220,110,.55),(.30,.35,145,70,.48)], .19),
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
def build(names=None, output=None):
    output = OUT if output is None else Path(output)
    selected = list(CUES) if names is None else names
    if len(set(selected)) != len(selected) or not set(selected) <= CUES.keys():
        raise ValueError("Unknown or duplicate feedback cue")
    output.mkdir(parents=True, exist_ok=True)
    for name in selected:
        duration, tones, noise = CUES[name]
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
        with wave.open(str(output/(name+".wav")), "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
            w.writeframes(struct.pack("<"+"h"*len(signal), *(round(v/peak*24500) for v in signal)))
        print(name, len(signal), "samples")
if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--names", nargs="+", help="Generate only these cues; default all")
    build(parser.parse_args().names)
