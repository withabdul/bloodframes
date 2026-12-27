import subprocess
import wave
from pathlib import Path

import numpy as np

RATE = 48000
LENGTH = 28
BEAT = 0.5
noise = np.random.default_rng(7)
assets = Path(__file__).parent / "assets"
assets.mkdir(exist_ok=True)


def clock(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def empty():
    return np.zeros((LENGTH * RATE, 2))


def place(track, sound, start, level=1.0, pan=0.0):
    first = int(start * RATE)
    sound = sound[: len(track) - first]
    track[first : first + len(sound), 0] += sound * level * np.sqrt((1 - pan) / 2)
    track[first : first + len(sound), 1] += sound * level * np.sqrt((1 + pan) / 2)


def smooth(signal, width):
    return np.convolve(signal, np.ones(width) / width, "same")


def thump(low=42, high=150, length=0.7):
    t = clock(length)
    pitch = low + (high - low) * np.exp(-t * 28)
    return np.sin(2 * np.pi * np.cumsum(pitch) / RATE) * np.exp(-t * 6)


def click(tone=1900, length=0.05):
    t = clock(length)
    return (0.5 * np.sin(2 * np.pi * tone * t) + 0.5 * noise.normal(size=len(t))) * np.exp(-t * 110)


def knock(tone):
    t = clock(0.16)
    body = np.sin(2 * np.pi * tone * t) + 0.5 * np.sin(2 * np.pi * tone * 2.76 * t)
    return (body * np.exp(-t * 38) + 0.35 * noise.normal(size=len(t)) * np.exp(-t * 160)) * 0.7


def hiss(length, rise):
    t = clock(length)
    return smooth(noise.normal(size=len(t)), 5) * np.sin(np.pi * (t / length) ** rise) ** 2


def bass(tone, length):
    t = clock(length)
    voice = sum(np.sin(2 * np.pi * tone * k * t) / k for k in range(1, 9))
    return voice * np.minimum(1, t * 200) * np.exp(-t * 5)


def chord(tones, length):
    t = clock(length)
    voices = sum(np.sin(2 * np.pi * f * t) + 0.4 * np.sin(2 * np.pi * f * 2.003 * t) for f in tones)
    return voices * np.minimum(1, t * 60) * np.exp(-t * 0.9) / len(tones)


RAMP = [(12.4, 13.4, 1, 1), (13.4, 13.7, 1, 0.2), (13.7, 14.6, 0.2, 0.2), (14.6, 14.9, 0.2, 1.3), (14.9, 99, 1.3, 1.3)]


def ramped(time):
    total = np.zeros_like(time)
    for start, end, first, last in RAMP:
        inside = np.clip(time, start, end) - start
        total += inside * (first + (last - first) * inside / (end - start) / 2)
    return total


def make_bed():
    bed = empty()
    notes = [55, 55, 65.41, 49]
    for step in range(int(24 / BEAT * 2)):
        time = step * BEAT / 2
        if 16 <= time < 17 or time < 3:
            continue
        note = notes[int(time // 4) % 4] * (2 if step % 8 in (3, 6) else 1)
        place(bed, bass(note, 0.3), time, 0.28 if step % 2 == 0 else 0.17)
    for beat in range(6, 48):
        time = beat * BEAT
        if 16 <= time < 17 or 13.5 <= time < 15:
            continue
        place(bed, thump(), time, 0.55)
        if time >= 9.5:
            place(bed, click(6000, 0.06), time + BEAT / 2, 0.16, 0.3)
    place(bed, chord([110, 164.81, 220, 277.18], 4), 24, 0.32)
    return bed


def make_hits():
    hits = empty()
    for index in range(18):
        place(hits, click(1500 + 130 * (index * 7 % 5)), 0.5 + 1.1 * (index + 0.5) / 18, 0.4, 0.15)
    for index in range(40):
        place(hits, click(1500 + 130 * (index * 7 % 5)), 20.2 + (index + 0.5) / 40, 0.3, 0.15)
    for time, level in [(2, 0.8), (3, 0.5), (4, 0.5), (6.5, 0.6), (7.5, 0.7), (9.5, 0.8), (12.5, 0.6), (16, 0.9), (24, 1)]:
        place(hits, thump(36, 190, 1.0), time, level)
    place(hits, hiss(0.7, 2), 2.9, 0.25)
    place(hits, knock(140), 8.4, 0.7, -0.2)
    place(hits, hiss(0.8, 3), 11.7, 0.35)
    times = np.arange(12.4, 16, 0.001)
    moved = ramped(times)
    for index in range(46):
        landing = np.searchsorted(moved, index * 0.052 + 0.3)
        if landing < len(times):
            place(hits, knock(330 + index * 9), times[landing], 0.42, np.sin(index * 0.13) * 0.6)
    place(hits, hiss(2.2, 0.8), 17.1, 0.4)
    ticks = 28
    for index in range(ticks):
        share = (index + 1) / ticks
        eased = np.sqrt(share / 2) if share < 0.5 else 1 - np.sqrt((1 - share) / 2)
        place(hits, click(900 + 40 * index), 21.4 + 1.6 * eased, 0.32)
    place(hits, hiss(0.5, 3), 23.5, 0.35)
    return hits


def save(name, track, peak):
    track = track * peak / np.abs(track).max()
    raw = assets / f"{name}.wav"
    with wave.open(str(raw), "wb") as file:
        file.setnchannels(2)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes((track * 32767).astype("<i2").tobytes())
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", raw, "-c:a", "aac", "-b:a", "128k", "-map_metadata", "-1", "-fflags", "+bitexact", assets / f"{name}.m4a"], check=True)
    raw.unlink()


save("bed", make_bed(), 0.6)
save("hits", make_hits(), 0.75)
