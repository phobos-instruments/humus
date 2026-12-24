---
name: drums-groove
description: Writes a drum loop in a named style and checks it is heard. Use when the person asks for a beat, a groove, drums, a rhythm or a pattern in a style such as house, techno, hip hop, rock or breakbeat. Skip when they only want a drum box's sound changed.
license: AGPL-3.0-only
metadata:
  humus-area: drums
  humus-groups: notes patch
  humus-triggers: beat beats groove grooves drums drum rhythm rhythms pattern patterns breakbeat
  humus-version: "1"
---

# Write a drum groove

Target: a loop that plays in the style asked, at the patch's tempo, heard through the output.

1. If Patch now has no box in the drums category, call list_classes and pick one from drums by the line beside it, preferring one that makes its own sound: a box marked [plays sound files you load] stays silent until set_param_text gives every lane you use a sound file. Add it, then in the next reply connect it to the output, or add_to_mix if a mixer feeds the output.
2. A drum box with a step grid: call steps on it to see its lanes, then set_steps for each lane you use, 16 steps a bar. A drum instrument without a grid: write_notes at bar 1 with loop true. A step sequencer that plays other boxes: connect each lane to the box it should play from the MIDI outlet steps gives for that lane, with midi true and no param.
3. Patterns, 16 steps a bar:
   - Four on the floor (house, techno): kick x...x...x...x..., clap or snare ....x.......x..., closed hat ..x...x...x...x.
   - Backbeat (rock, pop, hip hop): kick x.......x.x....., snare ....x.......x..., hat x.x.x.x.x.x.x.x.
   - Breakbeat (drum and bass): kick x.........x....., snare ....x.......x...
4. Leave the lanes you do not need as rests.
5. If Patch now says stopped, call transport with play_from_start.

## Starting points

House 120-126 BPM, techno 125-135, hip hop 85-95, drum and bass 170-176. Call set_tempo only when the person named a style and the tempo is far from it.

## Examples

Person: "give me a techno beat"
Calls: steps on the drum box, set_steps for kick, clap and hat lanes, transport play_from_start

Person: "add drums" with no drum box
Calls: list_classes, add (a drums box), then connect or add_to_mix, then steps and set_steps
