# Riff

An acid-box bassline sequencer of 1 to 32 steps that sends MIDI notes with gate, accent and slide per step.

Each step carries a note, a gate, an accent and a slide, the pattern language of the acid box. An accented step leaves at velocity 118, which is above the accent threshold in Acid, and a slide step holds its note just past the next note-on, which Acid reads as a legato glide. Eight banks each hold their own pattern; the bank buttons choose which one plays and which one the grid shows. It drives any other MIDI instrument as well, so cord its MIDI outlet to a Sampler or a Rhizome too.

## The grid

Drag in the note lane to set a step's pitch, which also gates it; right-click a step to rest it. The A and S rows toggle accent and slide. A slide into the same note ties it instead of striking it again. Right-click the A or S rows for Random, Clear, Nudge, Load riffs and Copy to another bank. Load riffs opens a browser over your Riffs library folder, with the ones you loaded before under Recent and Open a file for anything else. The riff you pick, or a file dropped on the grid, reads MIDI files and acid-box pattern dumps into the bank shown and the ones after it.

**Steps and Rate** The row under the bank buttons sets the pattern's shape. Steps is how many steps the bank showing plays before it loops, from 1 to 32; each bank keeps its own, so a bank of 12 against the bar starts the riff in a new place every pass, and new steps arrive as rests. Rate is how long each step lasts, for every bank: an eighth, a sixteenth or a thirty-second, or the triplet eighth and sixteenth marked T, three steps in the time of two. Swing leaves triplet steps alone, since a triplet already swings, unless SwingTriplets is on. Each change is one undo.

**Step chance** Click the % key at the grid's top right to see each step's chance as a bar, then drag up or down on a step to set how often it plays, from never to every time in steps of 5%. Cmd-drag (Ctrl-drag on Windows and Linux) does the same without switching. The % key is the View switch, so a mapped button or pad flips it too. Each step's chance is also a parameter, Chance_1 to Chance_32, so faders can be mapped to them. Right-click a step in chance view to map it. A step below 100% draws fainter and shows its chance above it, and Nudge moves the chances with the steps. The dice belong to the box: a patch plays the same steps on every play and every bounce, and two boxes roll their own. Each bank keeps its own chances, Copy to bank takes them along and Clear sets them back to sure.

## Parameters

**Transpose** Shifts the whole pattern in semitones.

**SwingFollow** Follow makes the pattern take the patch groove from the transport instead of its own Swing knob.

**Swing** Delays every second sixteenth, up to a triplet feel. Used only while Follow is off.

**SwingTriplets** Off, the default, plays triplet steps straight whatever Swing or the patch groove says. On, swing delays every second triplet step as it does every second sixteenth.

**Gate** Length of a non-slide note, as a fraction of the step.

**Velocity** Velocity of plain, non-accented notes.

**Bank** Which of the eight patterns plays, A to H.

**View** Steps or Chance: what the grid shows and edits. The % key switches it.

**Chance_1 to Chance_32** How often each step plays, from 0 to 100%. Each bank keeps its own.

**Nudge** Plays the riff that many steps later, or earlier below zero, wrapping around. The pattern itself stays as written, so it moves where a line lands against the kick without redrawing it.

## Recipe

**Acid line** Cord the MIDI outlet to an Acid. Draw a root note on steps 1, 4, 7, 11 and 14, an octave up on 8 and 16, accent steps 1 and 11, slide 7 into 8. Gate 0.5, Swing 0.2 with Follow off. Bring Transpose down by 5 for the breakdown.

## Related Organisms

Acid, Steps, Microdot
