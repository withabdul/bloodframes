import subprocess
import wave
from pathlib import Path

import numpy as np
from numpy.lib.stride_tricks import sliding_window_view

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
    voice = sum(np.sin(2 * np.pi * tone * k * t) / k**0.55 for k in range(1, 15))
    return np.tanh(voice * 0.7) * np.minimum(1, t * 200) * np.exp(-t * 5)


def chord(tones, length):
    t = clock(length)
    voices = sum(np.sin(2 * np.pi * f * t) + 0.4 * np.sin(2 * np.pi * f * 2.003 * t) for f in tones)
    return voices * np.minimum(1, t * 60) * np.exp(-t * 0.9) / len(tones)


RAMP = [(13, 13.6, 1.2, 1.2), (13.6, 13.85, 1.2, 0.2), (13.85, 14.4, 0.2, 0.2), (14.4, 14.65, 0.2, 1.6), (14.65, 99, 1.6, 1.6)]


def ramped(time):
    total = np.zeros_like(time)
    for start, end, first, last in RAMP:
        inside = np.clip(time, start, end) - start
        total += inside * (first + (last - first) * inside / (end - start) / 2)
    return total


ACCENTS = [(2, 0.8), (3, 0.5), (4, 0.5), (6.5, 0.6), (7.5, 0.7), (9.5, 0.8), (16, 0.9), (24, 1)]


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
        if 16 <= time < 17 or 13.5 <= time < 15 or time in dict(ACCENTS):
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
    for index in range(49):
        place(hits, click(1500 + 130 * (index * 7 % 5)), 20.2 + (index + 0.5) / 49, 0.3, 0.15)
    for time, level in ACCENTS:
        place(hits, thump(36, 190, 1.0), time, level)
    place(hits, hiss(1.0, 1.4), 2.95, 0.25)
    place(hits, knock(140), 8.4, 0.7, -0.2)
    place(hits, hiss(0.8, 2), 11.5, 0.35)
    place(hits, hiss(0.9, 1.2), 12.15, 0.3)
    times = np.arange(13, 16.2, 0.001)
    moved = ramped(times)
    for index in range(46):
        landing = np.searchsorted(moved, index * 0.052 + 0.34)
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


def shaped(track, drive, level):
    track = np.tanh(track / np.abs(track).max() * drive)
    return track * level / np.abs(track).max()


def limit(tracks, ceiling):
    reach = int(0.004 * RATE)
    peaks = np.abs(sum(tracks)).max(axis=1)
    held = sliding_window_view(np.pad(peaks, reach, mode="edge"), 2 * reach + 1).max(axis=1)
    gain = np.minimum(1, ceiling / np.maximum(held, 1e-9))
    gain = np.convolve(np.pad(gain, reach, mode="edge"), np.ones(2 * reach + 1) / (2 * reach + 1), "valid")
    return [track * gain[:, None] for track in tracks]


def save(name, track):
    raw = assets / f"{name}.wav"
    with wave.open(str(raw), "wb") as file:
        file.setnchannels(2)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes((np.clip(track, -1, 1) * 32767).astype("<i2").tobytes())
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", raw, "-c:a", "aac", "-b:a", "160k", "-map_metadata", "-1", "-fflags", "+bitexact", assets / f"{name}.m4a"], check=True)
    raw.unlink()


bed, hits = limit([shaped(make_bed(), 2.6, 0.62), shaped(make_hits(), 2.2, 0.72)], 0.47)
save("bed", bed)
save("hits", hits)
