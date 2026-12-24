# Matrix

A switching matrix that routes any of its inputs to any of its outputs, with a fade on every switch.

Use it to re-route signals live without re-cording the patch. Inputs and Outputs at the top of its panel set how many of each it has, from 1 to 16 apiece, and changing either keeps every cell that still fits; patches that use 4x4Matrix, 8x8Matrix or 16x16Matrix open in it as they were. Each cell joins one input to one output. Several inputs switched onto one output are mixed, and one input can feed several outputs at once. Turning a cell on fades the connection in over FadeTime and turning it off fades it out, so switching never clicks. Cord players or synths into the inputs and effects or a Mixer onto the outputs.

## Parameters

**FadeTime** Time in milliseconds for a connection to fade in or out after its cell changes. Keep it short to switch cleanly, or lengthen it to blend from one route to the next.

**Gate_1_1** Joins input 1 to output 1 while on, and so on for every input and output pair up to the size of the matrix. Map cells to MIDI notes or the Metapad to switch routes in performance.

## Recipe

**Effect selector** Cord one source into input 1 and three different effects onto outputs 1 to 3, then those effects into a Mixer. Set FadeTime to 300 and turn Gate_1_1 on. Switching Gate_1_2 on and Gate_1_1 off crossfades the source from the first effect to the second.

## Related Organisms

Mixer, Bus, Crossfader
