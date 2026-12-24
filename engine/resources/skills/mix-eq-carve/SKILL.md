---
name: mix-eq-carve
description: Clears masking by cutting the band where two sounds fight, measured with the spectrum. Use when the person says sounds mask each other, a part is boomy, harsh or thin, or the low end is crowded. Skip when they want the overall levels balanced; mix-balance does that.
license: AGPL-3.0-only
metadata:
  humus-area: mix
  humus-groups: measure patch params
  humus-triggers: low-end eq equalize equalise carve carving masking mask masked boomy harsh thin crowded frequency frequencies band bands highpass lowpass
  humus-version: "1"
---

# Carve the bands

Target: no band where two boxes are both loud, and every box still heard.

1. If Patch now says stopped, call transport with play.
2. Call spectrum. Note each band where two boxes are both loud: they mask each other there.
3. In each such band choose the box that matters less there: keep the kick and the bass in the lows, the lead in the mids.
4. Describe that box with filter "cutoff tone low high". If it has a cutoff or tone control, move it away from the shared band: a lower cutoff for harshness, less low end for boom.
5. If it has none, call list_classes, add a box from the Filters category, and put it between that box and where it went: disconnect the old cord, then connect through the new box.
6. Call spectrum again and say which band changed and by how much. Stop after three rounds.

## Examples

Person: "the hats are harsh"
Calls: spectrum, describe on the hats, set_param on its cutoff, spectrum

Person: "the low end is crowded"
Calls: spectrum, describe on the pad, set_param to cut its lows, spectrum
