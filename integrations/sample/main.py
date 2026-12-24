# SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
# SPDX-License-Identifier: MIT
"""The sample integration: a small program to copy and change.

integration.json says what this program offers and where it appears:
  - make-tone, on a sound slot (right-click a box's sound file): writes a WAV
    file, and Humus puts it in that slot as one Undo step;
  - describe-box, on any box: asks Humus about the box and answers in words;
  - fit-tempo, on the canvas: reads the song and sets the tempo, which is an
    edit, so the manifest asks for the "edit" permission;
  - check, a button in the integration's settings window.

Humus starts this program with the Python chosen in the settings
("runtime" in integration.json), the first time one of its commands is
chosen, and stops it after two idle minutes. humus_integration.py, beside this
file, does the talking; it is a copy of sdk/integrations/python in the Humus
source, and a new copy can replace it at any time.

Try it without the app, from a Humus source build:
    engine/build/hum integration check integrations/sample
    engine/build/hum integration run integrations/sample make-tone --input '{"note": "C4"}'
"""
import math
import os
import platform
import re
import struct
import wave

from humus_integration import Failure, File, Integration

RATE = 48000
NOTES = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}

# One Integration per program. Its decorators register the commands, and
# humus.run() at the bottom answers Humus until it closes the conversation.
humus = Integration()


def midi_note(text):
    """A3, C#4, Bb2 or a MIDI number, with middle C as C4 (MIDI 60)."""
    text = str(text).strip()
    if re.fullmatch(r"\d{1,3}", text):
        return int(text)
    named = re.fullmatch(r"([A-Ga-g])([#b]?)(-?\d)", text)
    if not named:
        # Failure is the way to say no: the person reads its message on the
        # command's card, and the program keeps running.
        raise Failure(f"'{text}' is not a note; write it like A3 or C#4")
    letter, accidental, octave = named.groups()
    shift = {"#": 1, "b": -1}.get(accidental, 0)
    return 12 * (int(octave) + 1) + NOTES[letter.lower()] + shift


def sample_of(shape, phase):
    if shape == "square":
        return 1.0 if phase < 0.5 else -1.0
    if shape == "triangle":
        return 4.0 * abs(phase - 0.5) - 1.0
    return math.sin(2.0 * math.pi * phase)


def free_name(folder, stem):
    path, n = os.path.join(folder, stem + ".wav"), 2
    while os.path.exists(path):
        path, n = os.path.join(folder, f"{stem}-{n}.wav"), n + 1
    return path


@humus.command("make-tone")
def make_tone(call):
    # call.input holds the command's input, with every default from the
    # manifest already filled in by Humus.
    note = midi_note(call.input.get("note", "A3"))
    seconds = float(call.input.get("seconds", 4))
    shape = call.input.get("shape", "sine")
    # call.settings holds the settings as they were when the call started.
    gain = 10 ** (float(call.settings.get("level") or -12) / 20)
    hertz = 440.0 * 2 ** ((note - 69) / 12)

    # call.folder is where Humus wants a file answer written: the
    # integration's Downloads folder for a command chosen on a slot.
    os.makedirs(call.folder, exist_ok=True)
    path = free_name(call.folder, f"tone-{call.input.get('note', 'A3')}-{shape}")
    frames = int(seconds * RATE)
    fade = min(frames // 2, RATE // 100)
    steps = 10
    # Write beside the final name and rename at the end, so a Stop or an
    # error never leaves a half-written file where Humus looks.
    partial = path + ".part"
    try:
        with wave.open(partial, "wb") as out:
            out.setnchannels(2)
            out.setsampwidth(2)
            out.setframerate(RATE)
            for step in range(steps):
                # call.check() raises Cancelled once the person pressed Stop;
                # the library answers "stopped" for you. Check between steps.
                call.check()
                # progress(done, total, message) moves the bar on the card.
                call.progress(step, steps, f"{seconds * step / steps:.1f} of {seconds:g} seconds written")
                first, last = frames * step // steps, frames * (step + 1) // steps
                chunk = bytearray()
                for i in range(first, last):
                    edge = min(1.0, i / fade, (frames - 1 - i) / fade) if fade else 1.0
                    level = int(32767 * gain * edge * sample_of(shape, (i * hertz / RATE) % 1.0))
                    chunk += struct.pack("<hh", level, level)
                out.writeframes(bytes(chunk))
    except BaseException:
        if os.path.exists(partial):
            os.remove(partial)
        raise
    os.replace(partial, path)
    # File(path) is a file answer: Humus puts it in the slot, as one Undo step.
    return File(path, hertz=round(hertz, 2))


@humus.command("describe-box")
def describe_box(call):
    # A box command knows its box: call.box is its name in the patch.
    # call.humus() calls a Humus API operation (sdk/api/humus-api.json) and
    # returns its answer as data. The manifest's "read" permission allows it.
    described = call.humus("describe", name=call.box)
    controls = len(described.get("params") or [])
    about = (described.get("about") or "").rstrip(".")
    said = f"{call.box} is a {described.get('class')}"
    if about:
        said += f": {about[0].lower()}{about[1:]}"
    # A string answer is text: Humus shows it, because the command's result
    # is "text".
    return f"{said}. It has {controls} control{'s' if controls != 1 else ''}."


@humus.command("fit-tempo")
def fit_tempo(call):
    bars = int(call.input["bars"])
    seconds = float(call.input["seconds"])
    song = call.humus("song")
    top, bottom = (int(n) for n in str(song.get("meter") or "4/4").split("/"))
    beats = bars * top * 4 / bottom
    bpm = round(beats * 60 / seconds, 2)
    if not 20 <= bpm <= 300:
        raise Failure(f"{bars} bars in {seconds:g} seconds needs {bpm:g} BPM; Humus plays 20 to 300")
    # An edit through Humus is one Undo step, here as everywhere. It needs
    # the "edit" permission, which the manifest asks for.
    call.humus("set_tempo", bpm=bpm)
    return f"{bars} bars of {top}/{bottom} now last {seconds:g} seconds, at {bpm:g} BPM"


@humus.command("check")
def check(call):
    # The settings window's Check button runs this (contributes.actions).
    return f"Python {platform.python_version()} runs the sample integration"


if __name__ == "__main__":
    humus.run()
