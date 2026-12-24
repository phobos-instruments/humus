---
name: mix-balance
description: Balances the levels of every sound in the playing patch by measuring, not guessing. Use when the person asks to mix, balance or level the song, or says a sound is buried, lost, muddy, fighting, too loud or too quiet. Skip when they only ask how loud it is; listen-levels does that.
license: AGPL-3.0-only
metadata:
  humus-area: mix
  humus-groups: mix measure params
  humus-triggers: mix mixing balance rebalance buried lost muddy sit sits headroom fighting louder quieter too-loud too-quiet
  humus-version: "1"
---

# Balance the mix

Target: nothing clips, the master peaks between 0.5 and 0.7, and the sound the person named sits on top. If they named nothing, keep the drums and the lead on top and say so.

1. If Patch now says stopped, call transport with play.
2. Call automix once. It sets every source by measurement.
3. Call levels. Note the master peak and every box above 0.9.
4. A box the person wants louder, or one that is lost: lower the others rather than raising it. Describe a box before setting a parameter you have not seen.
5. A box above 0.9: lower its level by about a third. Never raise the quiet ones to make up for it.
6. Muddy, or two sounds fighting: call spectrum, and lower the one that is not the bass or the kick in the band they share.
7. Call levels again. Stop when nothing is above 0.9 and the master is between 0.5 and 0.7, or after three rounds.

## Starting points

- The lead about 3 dB above the rest; a pad about 6 dB under the lead.
- The kick and the bass carry the low end: when they fight, lower the bass a little rather than the kick.

## Examples

Person: "the kick gets lost"
Calls: automix, levels, set_param on the bass's level (a third lower), levels

Person: "it is clipping"
Calls: levels, set_param on the loudest box's level, levels
