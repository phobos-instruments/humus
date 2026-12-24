// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: MIT
//
// The sample integration in JavaScript: the same program as
// integrations/sample/main.py, to copy and change.
//
// integration.json says what this program offers and where it appears:
//   - make-tone, on a sound slot (right-click a box's sound file): writes a
//     WAV file, and Humus puts it in that slot as one Undo step;
//   - describe-box, on any box: asks Humus about the box and answers in words;
//   - fit-tempo, on the canvas: reads the song and sets the tempo, which is an
//     edit, so the manifest asks for the "edit" permission;
//   - check, a button in the integration's settings window.
//
// Humus starts this program with the Node.js chosen in the settings
// ("runtime" in integration.json), the first time one of its commands is
// chosen, and stops it after two idle minutes. humus-integration.js, beside
// this file, does the talking; it is a copy of sdk/integrations/node in the
// Humus source, and a new copy can replace it at any time.
//
// Try it without the app, from a Humus source build:
//   engine/build/hum integration check integrations/sample-node
//   engine/build/hum integration run integrations/sample-node make-tone --input '{"note": "C4"}'
'use strict';

const fs = require('fs');
const path = require('path');
const { Failure, File, Integration } = require('./humus-integration');

const RATE = 48000;
const NOTES = { c: 0, d: 2, e: 4, f: 5, g: 7, a: 9, b: 11 };

// One Integration per program. command() registers each command, and
// humus.run() at the bottom answers Humus until it closes the conversation.
const humus = new Integration();

// A3, C#4, Bb2 or a MIDI number, with middle C as C4 (MIDI 60).
function midiNote(text) {
  const written = String(text).trim();
  if (/^\d{1,3}$/.test(written)) return Number(written);
  const named = /^([A-Ga-g])([#b]?)(-?\d)$/.exec(written);
  // A Failure is the way to say no: the person reads its message on the
  // command's card, and the program keeps running.
  if (!named) throw new Failure(`'${written}' is not a note; write it like A3 or C#4`);
  const [, letter, accidental, octave] = named;
  const shift = { '#': 1, b: -1 }[accidental] || 0;
  return 12 * (Number(octave) + 1) + NOTES[letter.toLowerCase()] + shift;
}

function sampleOf(shape, phase) {
  if (shape === 'square') return phase < 0.5 ? 1 : -1;
  if (shape === 'triangle') return 4 * Math.abs(phase - 0.5) - 1;
  return Math.sin(2 * Math.PI * phase);
}

function freeName(folder, stem) {
  let file = path.join(folder, `${stem}.wav`);
  for (let n = 2; fs.existsSync(file); n += 1) file = path.join(folder, `${stem}-${n}.wav`);
  return file;
}

function wavHeader(frames) {
  const header = Buffer.alloc(44);
  const bytes = frames * 4;
  header.write('RIFF', 0);
  header.writeUInt32LE(36 + bytes, 4);
  header.write('WAVEfmt ', 8);
  header.writeUInt32LE(16, 16);
  header.writeUInt16LE(1, 20);
  header.writeUInt16LE(2, 22);
  header.writeUInt32LE(RATE, 24);
  header.writeUInt32LE(RATE * 4, 28);
  header.writeUInt16LE(4, 32);
  header.writeUInt16LE(16, 34);
  header.write('data', 36);
  header.writeUInt32LE(bytes, 40);
  return header;
}

humus.command('make-tone', async (call) => {
  // call.input holds the command's input, with every default from the
  // manifest already filled in by Humus.
  const note = midiNote(call.input.note ?? 'A3');
  const seconds = Number(call.input.seconds ?? 4);
  const shape = call.input.shape ?? 'sine';
  // call.settings holds the settings as they were when the call started.
  const gain = 10 ** (Number(call.settings.level ?? -12) / 20);
  const hertz = 440 * 2 ** ((note - 69) / 12);

  // call.folder is where Humus wants a file answer written: the
  // integration's Downloads folder for a command chosen on a slot.
  fs.mkdirSync(call.folder, { recursive: true });
  const file = freeName(call.folder, `tone-${call.input.note ?? 'A3'}-${shape}`);
  const frames = Math.floor(seconds * RATE);
  const fade = Math.min(Math.floor(frames / 2), RATE / 100);
  const steps = 10;
  // Write beside the final name and rename at the end, so a Stop or an error
  // never leaves a half-written file where Humus looks.
  const partial = `${file}.part`;
  const out = fs.openSync(partial, 'w');
  try {
    fs.writeSync(out, wavHeader(frames));
    for (let step = 0; step < steps; step += 1) {
      // call.check() throws once the person pressed Stop, and the library
      // answers "stopped" for you. Check between steps of work.
      call.check();
      // progress(done, total, message) moves the bar on the card.
      call.progress(step, steps, `${((seconds * step) / steps).toFixed(1)} of ${seconds} seconds written`);
      const first = Math.floor((frames * step) / steps);
      const last = Math.floor((frames * (step + 1)) / steps);
      const chunk = Buffer.alloc((last - first) * 4);
      for (let i = first; i < last; i += 1) {
        const edge = fade ? Math.min(1, i / fade, (frames - 1 - i) / fade) : 1;
        const level = Math.trunc(32767 * gain * edge * sampleOf(shape, ((i * hertz) / RATE) % 1));
        chunk.writeInt16LE(level, (i - first) * 4);
        chunk.writeInt16LE(level, (i - first) * 4 + 2);
      }
      fs.writeSync(out, chunk);
      // Give the Stop a moment to arrive between steps.
      await new Promise((resolve) => setImmediate(resolve));
    }
  } catch (failed) {
    fs.closeSync(out);
    fs.rmSync(partial, { force: true });
    throw failed;
  }
  fs.closeSync(out);
  fs.renameSync(partial, file);
  // A File is a file answer: Humus puts it in the slot, as one Undo step.
  return new File(file, { hertz: Math.round(hertz * 100) / 100 });
});

humus.command('describe-box', async (call) => {
  // A box command knows its box: call.box is its name in the patch.
  // call.humus() calls a Humus API operation (sdk/api/humus-api.json) and
  // resolves to its answer as data. The manifest's "read" permission allows it.
  const described = await call.humus('describe', { name: call.box });
  const controls = (described.params || []).length;
  const about = (described.about || '').replace(/\.$/, '');
  let said = `${call.box} is a ${described.class}`;
  if (about) said += `: ${about[0].toLowerCase()}${about.slice(1)}`;
  // A string answer is text: Humus shows it, because the command's result
  // is "text".
  return `${said}. It has ${controls} control${controls !== 1 ? 's' : ''}.`;
});

humus.command('fit-tempo', async (call) => {
  const bars = Math.trunc(Number(call.input.bars));
  const seconds = Number(call.input.seconds);
  const song = await call.humus('song');
  const [top, bottom] = String(song.meter || '4/4').split('/').map(Number);
  const beats = (bars * top * 4) / bottom;
  const bpm = Math.round(((beats * 60) / seconds) * 100) / 100;
  if (bpm < 20 || bpm > 300) {
    throw new Failure(`${bars} bars in ${seconds} seconds needs ${bpm} BPM; Humus plays 20 to 300`);
  }
  // An edit through Humus is one Undo step, here as everywhere. It needs the
  // "edit" permission, which the manifest asks for.
  await call.humus('set_tempo', { bpm });
  return `${bars} bars of ${top}/${bottom} now last ${seconds} seconds, at ${bpm} BPM`;
});

// The settings window's Check button runs this (contributes.actions).
humus.command('check', async () => `Node.js ${process.versions.node} runs the sample integration`);

humus.run();
