---
name: listen-levels
description: Measures how loud each sound is while the patch plays and reports the numbers. Use when the person asks how loud it is, whether it clips, what is loudest or quietest, or what masks what. Skip when they ask to fix the balance; mix-balance does that.
license: AGPL-3.0-only
metadata:
  humus-area: listen
  humus-groups: measure
  humus-triggers: loudness loudest quietest clipping peak peaks measure meter metering level levels
  humus-version: "1"
---

# Measure the levels

Target: numbers the person can act on, never an opinion.

1. If Patch now says stopped, call transport with play.
2. Call levels. If they ask about tone, mud or what masks what, call spectrum too.
3. Report: the master peak, the loudest three boxes, every box above 0.9 (it may clip) and every box below 0.05 (barely heard). 1.0 is full scale; give dBFS beside each number.
4. With spectrum: name two boxes loud in the same band, since those mask each other.
5. Change nothing. Offer the fix in one sentence instead.

## Examples

Person: "is it clipping?"
Calls: levels
Answer: "No: the master peaks at 0.82 (-1.7 dBFS). The kick is loudest at 0.74. Want me to balance it?"

Person: "why does it sound muddy?"
Calls: levels, then spectrum
Answer: "Bass and Pad are both loud in the low mids, so they mask each other. Lowering Pad there would clear it."
