# VideoMix

A video mixer for two to eight feeds, laid out like a DJ mixer: a fader per channel, a crossfader between two sides, and a Cue for watching the next clip before it goes out.

Inputs sets how many feeds it takes. Each channel has a fader, a switch that puts it on side A, side B or Thru, and M and S buttons. The channels on side A mix into one picture and the channels on side B into another, and the crossfader dissolves from A to B. Thru channels skip the crossfader and join the picture beside it, so only their own fader decides how much of them shows. Each fader brings its channel into the picture, and when the faders together come to more than a full picture the channels share it by their faders: two channels at full on one side show half each, and a Thru channel at full beside a full crossfade takes half the frame. Short of a full picture, a fader fades its channel toward black.

M takes a channel off the Mix outlet, and S plays only the soloed channels there, as on Mixer: a muted channel stays off even when soloed, Alt-click any M or S to set them all the same way, and Cmd-click (Ctrl-click) an S to play only that channel. Cue still shows a muted channel, so you can line it up before you bring it back.

Every size starts laid out for mixing. Up to four inputs the first channel is on A and the last on B, with any between on Thru (A B, A T B, A T T B); from five up half the channels are on each side, with the middle one on Thru when the count is odd, so eight is four on A and four on B. The first channel of each side starts with its fader up and the rest down, so the crossfader works straight away. Changing Inputs keeps every channel's side, fader and buttons as you left them, and the crossfader and Curve too; a channel it adds starts where a new mixer of that size has it.

Cue is the VJ's headphones. Press it on a channel and the second outlet, Cue, shows that channel at full strength whatever its fader and the crossfader say, so you can find the moment in a clip before you bring it in. With more than one cued they stack in order, and with none Cue shows the same picture as Mix, the main outlet. Cord Mix to the VideoOut on the projector and Cue to a second VideoOut you keep on your own screen.

## Parameters

**Inputs** How many feeds, from 2 to 8. Cords stay on their inlets when you change the count; a cord on an inlet the new size does not have moves to a free one or is dropped. Every channel keeps its side, fader and buttons, and a channel added starts where a new mixer of that size has it.

**Level 1 to 8** The channel faders: how much of the picture each channel brings.

**Side 1 to 8** A, B or Thru (T where the channels are narrow): which side of the crossfader the channel plays on, or Thru to pass over the crossfader.

**Cue 1 to 8** Sends the channel to the Cue outlet, before its fader.

**Mute 1 to 8** Takes the channel off the Mix outlet. Cue still shows it.

**Solo 1 to 8** While any channel is soloed, only the soloed channels reach the Mix outlet. A muted channel stays off even when soloed.

**Fade** The crossfader. 0 is all of side A, 1 is all of side B, and between is a dissolve shaped by Curve. A new mixer starts in the middle.

**Cut A, Cut B** Hold one to jump the crossfader to its side until you let go, for a hard cut; hold both to sit in the middle.

**Curve** The law of the dissolve, the same knob as on Crossfader. At 0 it is linear, so halfway through both sides sit at half brightness and the frame dims. Higher keeps each side bright further across the fade; two thirds is the equal-power law, and 1 is the hard version.

## Recipe

**Bar-synced swap** Cord a VideoPlayer into inlet 1, a CameraIn into inlet 2 and the outlet into a VideoOut. Set Curve to two thirds and add an LFO, then right-click Fade, choose Control with and pick the LFO, and set the LFO to sync at 8 beats with a square wave so the feeds swap on the bar.

**Two decks and a monitor** Set Inputs to 4 and cord two VideoPlayers into channels 1 and 4, the decks on A and B, and a third VideoPlayer with a logo, or a CameraIn, into channel 2 on Thru. Cord Mix to the projector's VideoOut and Cue to a VideoOut on your laptop screen. Cue the deck you want next, find its moment, then throw the crossfader over to its side, and raise channel 2 when you want the logo in the mix.

## Related Organisms

Crossfader, Lumen, VideoPlayer, VideoOut
