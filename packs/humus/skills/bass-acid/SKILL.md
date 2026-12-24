---
name: bass-acid
description: Writes a squelchy acid line on an Acid box, with accents and slides, and sets its filter to bite. Use when the person asks for an acid line, an acid bass or a squelchy, resonant bass.
license: AGPL-3.0-only
metadata:
  humus-area: bass
  humus-groups: notes patch params
  humus-triggers: acid squelch squelchy squelching resonant
  humus-version: "1"
---

# An acid line

Target: an Acid box plays a one bar line that loops, heard over the rest.

1. If the patch has no Acid box, call add with class Acid, then add_to_mix.
2. Call write_notes on it with bars 1 and loop true: sixteen steps of sixteenth notes (length 0.25) around C2, or the key the person named, with a few octave jumps and two or three rests. Give about a quarter of the notes velocity 120 for accents and the rest 80. Make two or three notes length 0.5 so they run into the next one and slide.
3. Call set_param on the Acid box: Cutoff about 400, Resonance about 9, EnvMod about 0.7, Squelch about 0.8, Glide about 80.
4. If Patch now says stopped, call transport with play.

## Examples

Person: "make an acid line"
Calls: add with class Acid, add_to_mix, write_notes, set_param on Cutoff and Resonance, transport

Person: "make the acid bass more squelchy"
Calls: set_param on Resonance and Squelch
