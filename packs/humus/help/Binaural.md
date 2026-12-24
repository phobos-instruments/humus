# Binaural

Makes any sound beat between your ears.

Each ear gets its own frequency shift: the left is lowered by half the Spread and the right raised by half, so every partial of the sound is exactly Spread hertz apart from one ear to the other. On headphones the two ears hear one sound that beats, swirls or flutters at that rate, the same for a sine, a pad or a whole mix. It adds the same number of hertz to everything rather than changing the pitch, so nothing is cut into grains or stretched, and the sound stays clean.

Mixed to mono, with the Mono button or by speakers that blend the two ears, the beat turns into a wobble in volume at the same rate. The effect is clearest on tones below about 1000 Hz; on bright or noisy material it is more of a swirl than a beat. Each ear moves by half the Spread, which is nothing on a high note but can be heard as a detune on deep bass when the Spread is wide.

## Parameters

**Spread** How many hertz apart the two ears are. Positive raises the right ear, negative raises the left, which turns the swirl the other way; 0 passes the sound through. Below about 2 Hz the image drifts slowly; from about 4 to 30 Hz it beats. Double-click the fader to type an exact value.

**Range** How fine the fader's steps are and how far it reaches each side of 0: hundredths of a hertz up to 1 Hz, tenths up to 10 Hz, whole hertz up to 100 Hz, or tens up to 1000 Hz. Picking another range leaves the fader where it is and scales Spread with it, so 6 Hz becomes 60 Hz a range up. Past about 40 Hz the two ears stop beating and become two different sounds, from a wide detune to a metallic split. Spread never goes past the range you pick.

**Mono** Mixes the two ears together after they are shifted. Off, each ear keeps its own frequency, for headphones; on, both ears get the mix, and the sound wobbles down to silence Spread times a second, on speakers too.

## Recipe

**Beating sine** Cord a TestGen into Binaural with Spread 6, listen on headphones, and a steady tone beats six times a second. Pull Spread down to 0.3 for a slow turn instead.

**Swirling pad** Cord a sustained Rhizome pad in with Spread 1.5, and the chord drifts around your head without changing its tune.

**Speaker wobble** Turn Mono on with Spread 4, and a held note wobbles four times a second through any speaker.
