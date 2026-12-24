---
name: design-find-sound
description: Finds a sound file in the person's Library and loads it into a box that plays files. Use when the person asks for a sample, a loop or a sound from their files or folders.
license: AGPL-3.0-only
metadata:
  humus-area: design
  humus-groups: files params patch
  humus-triggers: sample samples loop loops library wav search find
  humus-version: "1"
---

# Find a sound

Target: the file the person asked for plays in the patch.

1. Call find_files with kind sample and the words they used, such as "kick" or "vinyl loop". Take the best rated match; if none fits, try fewer words once.
2. Pick the box to load it into: one from the Players category that the person named or that already plays files. If there is none, call list_classes, add a box from the Players category and call add_to_mix.
3. Describe that box to find its file parameter, then call set_param_text with the path find_files gave.
4. If Patch now says stopped, call transport with play, and say which file you loaded.

## Examples

Person: "load a vinyl crackle loop"
Calls: find_files with words "vinyl crackle" and kind sample, describe on the player, set_param_text with the path

Person: "find me a snare sample"
Calls: find_files with words "snare" and kind sample, add a player, add_to_mix, set_param_text
