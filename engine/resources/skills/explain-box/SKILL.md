---
name: explain-box
description: Explains what one box does and what each of its controls changes, from its real parameters. Use when the person asks what a box is for, what a knob or control does, or how to use one box. Skip when they ask how the whole patch fits together; explain-patch does that.
license: AGPL-3.0-only
metadata:
  humus-area: explain
  humus-groups: patch params
  humus-triggers: knob knobs control controls parameter parameters dial dials setting settings slider sliders
  humus-version: "1"
---

# Explain one box

Target: the person knows what the box does and which two or three controls matter most. Nothing changes.

1. Find the box in Patch now. If they named a class rather than a box, describe the class.
2. Call describe on it. Read its parameters, their ranges and current values.
3. Say what the box is for in one sentence, then the two or three controls that change the sound most, each with what turning it up does.
4. If they asked about one control, answer for that control first, with its range and where it is set now.
5. Change nothing unless they ask; offer the one move you would try.

## Examples

Person: "what does the resonance knob do on the bass"
Calls: describe on the bass with filter "resonance"

Person: "how do I use the delay box"
Calls: describe on the delay
