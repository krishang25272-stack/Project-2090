"""Generate original 24 kHz PCM placeholders using Unreal's bundled Python."""

from array import array
from math import exp, pi, sin
from pathlib import Path
from random import Random
import wave

RATE = 24000
TAU = 2 * pi
OUT = Path(__file__).resolve().parents[1] / "Saved" / "Project2090AudioWav"
OUT.mkdir(parents=True, exist_ok=True)


def write(name, samples, channels=1):
    pcm = array("h", (round(max(-0.96, min(0.96, sample)) * 32767) for sample in samples))
    with wave.open(str(OUT / f"{name}.wav"), "wb") as output:
        output.setparams((channels, 2, RATE, 0, "NONE", "not compressed"))
        output.writeframes(pcm.tobytes())


def transient(name, seconds, seed, low, grain, resonances, taps=(0,)):
    """Short filtered noise with damped original resonances and optional secondary contacts."""
    rng = Random(seed)
    body = air = 0.0
    for_frame = []
    frames = round(RATE * seconds)
    for i in range(frames):
        t = i / RATE
        white = rng.uniform(-1, 1)
        body += 0.040 * (white - body)
        air += 0.36 * (white - air)
        sound = 0.0
        for j, onset in enumerate(taps):
            age = t - onset
            if age < 0:
                continue
            attack = min(1.0, age * 240)
            tone = sum(a * sin(TAU * (f * age + bend * age * age)) * exp(-decay * age)
                       for f, a, decay, bend in resonances)
            texture = body * low * exp(-15 * age) + (air - body) * grain * exp(-24 * age)
            sound += attack * (tone + texture) * (0.64 ** j)
        for_frame.append(sound * min(1.0, (frames - i - 1) / 330))
    write(name, for_frame)


def bed(name, duration, seed, base, wind, drone, stereo):
    """Periodic modulation and wrapped noise give seamless long ambient loops."""
    n = duration * RATE
    rng = Random(seed)
    noises = [rng.uniform(-1, 1) for _ in range(n)]
    air = body = 0.0
    for white in noises[-4096:]:
        air += 0.014 * (white - air)
        body += 0.0018 * (white - body)
    signal = array("f")
    for i, white in enumerate(noises):
        t = i / RATE
        phase = TAU * i / n
        air += 0.014 * (white - air)
        body += 0.0018 * (white - body)
        swell = 0.49 + 0.22 * sin(phase * 3) + 0.12 * sin(phase * 7 + 1.1)
        distant = (0.5 + 0.5 * sin(phase * 2 - 0.9)) ** 5
        carrier = sin(TAU * base * t + 0.7 * sin(phase * 4)) + 0.24 * sin(TAU * (base + 19) * t)
        base_mix = wind * (air * 0.64 + body * 1.8) * swell + drone * carrier * (0.35 + 0.5 * distant)
        signal.append(base_mix)
        if stereo:
            signal.append(base_mix * 0.87 + wind * (air - body) * 0.21 * sin(phase * 5 + 0.3))
    write(name, signal, 2 if stereo else 1)


def signal(name, seconds, notes, seed):
    transient(name, seconds, seed, 0.09, 0.11,
              tuple((note, 0.14 / (j + 1), 5.2 + j, -12 if j == 0 else 0) for j, note in enumerate(notes)),
              (0, 0.10, 0.22) if seconds > 0.55 else (0,))


bed("Bed_City", 37, 2090, 44, 0.79, 0.040, True)
bed("Bed_Underground", 43, 2091, 29, 0.54, 0.080, True)
bed("Creature1_CloakLoop", 9, 903, 133, 0.53, 0.052, False)
bed("Creature2_CloakLoop", 11, 904, 86, 0.64, 0.064, False)
bed("Creature3_Presence", 13, 905, 36, 0.55, 0.10, False)

transient("World_CreakA", 1.4, 41, 0.29, 0.38, ((205, .08, 3.6, -64), (466, .034, 4.4, -105)), (0, .24, .58))
transient("World_CreakB", 1.12, 42, 0.37, 0.29, ((154, .1, 4.0, 55), (284, .05, 4.4, 42)), (0, .31))
transient("Step_Walk", .23, 10, .75, .47, ((104, .13, 26, -42),), (0, .069))
transient("Step_Sprint", .2, 12, .95, .65, ((82, .21, 25, -54),), (0, .040))
transient("Step_Crouch", .26, 13, .36, .34, ((133, .084, 31, -80),), (0, .082))
transient("Step_Land", .34, 14, 1.18, .50, ((66, .22, 18, -33), (122, .06, 29, 0)), (0, .065))
transient("Creature1_Step", .19, 21, .29, .45, ((221, .092, 26, 125),), (0, .059))
transient("Creature2_Step", .30, 22, .76, .44, ((100, .17, 22, -99), (273, .046, 20, 72)), (0, .084, .127))
transient("Creature3_Step", .40, 23, .99, .31, ((49, .23, 14, -15), (92, .1, 23, -32)), (0, .072))
transient("Creature1_Shift", .58, 31, .23, .66, ((291, .1, 8, -170), (407, .06, 11, -220)), (0, .14))
transient("Creature2_Shift", .68, 32, .41, .40, ((139, .15, 6, 101), (189, .057, 10, 78)), (0, .12, .24))
transient("FX_Impact", .22, 71, .62, .73, ((145, .112, 29, -150),))
transient("FX_HeavyWorld", .49, 72, 1.13, .59, ((60, .24, 14, -21), (156, .062, 11, -121)), (0, .11))
transient("FX_HeavyCreature", .38, 73, .8, .88, ((86, .19, 14, -68), (223, .096, 23, -160)))
transient("FX_Stagger", .23, 74, .51, .37, ((94, .13, 23, -66), (168, .059, 29, -34)))
signal("FX_Action", .18, (192, 337, 458), 75)
signal("FX_Reload", .38, (322, 178, 503), 76)
signal("FX_Empty", .14, (210, 295), 77)
signal("UI_Menu", .19, (476, 667), 79)
signal("UI_Checkpoint", .65, (261, 392, 523), 80)
signal("UI_Objective", .49, (349, 523, 698), 81)
signal("UI_Relay", .75, (316, 421, 632, 842), 82)
signal("UI_MissionComplete", 1.15, (196, 294, 392, 587), 83)
signal("UI_MissionDefeat", .84, (146, 184, 220), 84)

print(f"Generated {len(list(OUT.glob('*.wav')))} procedural WAVs in {OUT}")
