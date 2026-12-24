---
name: explain-patch
description: Explains what the patch does and why something is silent, from what Humus already knows, without changing anything. Use when the person asks what this patch is or does, how the sound flows, or why they hear nothing. Skip when they ask for a change.
license: AGPL-3.0-only
metadata:
  humus-area: explain
  humus-groups: patch params
  humus-triggers: explain what why how silent nothing hear hearing understand does doing works flow
  humus-version: "1"
---

# Explain the patch

Target: the person understands what they hear, or why they hear nothing.

1. Read Patch now. It says each box, its category, what plays it and whether it is heard.
2. For a question about one box's settings, call describe on that box with the words they used as the filter.
3. Answer in the order the sound flows: what plays, what makes sound, what shapes it, where it is heard.
4. Silence nearly always has one of two causes, and Patch now shows both: nothing plays the box, or its cords do not reach the output. Name the box and the cause, and say what would fix it in one sentence.
5. Stop there. Call no editing tool unless they ask for the change.

## Examples

Person: "why is the bass silent?"
Patch now: Bass (synths): not heard; nothing plays it yet.
Answer: "Nothing plays Bass yet, and its cords do not reach the output. Ask me to give it notes and connect it, and I will."

Person: "what does this patch do?"
Answer, from Patch now only: "A drum box plays its own steps into the mixer, which is heard. The bass synth is in the patch but nothing plays it, so it is silent."
