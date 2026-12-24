# Director

A cue list you play live. Each cue sets any controls in the patch, at once or gliding over a few seconds, and you fire cues with the big play button (GO), with each cue's own play button or with notes.

A cue is a short list of commands. Each command starts with what it does: Set a control anywhere in the patch (choose the box, then one of its controls, listed under the sections of its panel), the transport's Tempo, Play or Stop, or Recall a Metapad snapshot. Then comes the value to reach, or the option for a choice, and a time: a time of 0 jumps there at once, a longer time glides from wherever the control is now, along a straight, smooth or fast-in curve. Switches, choices and actions such as the transport's Play and Stop always jump. A value you type counts at once, so a cue fired straight after uses it, and it stays inside the control's range (hover the field to see it). The round play button at the end of a command runs just that command, without moving GO on; it lights while its command runs, whichever way it was fired.

Show the cues as a List to read and edit them, or as Pads to hit them live. Click a cue in the list to edit it below: its name, what plays it and its commands. A pad fires its cue when clicked and shows it below too. The cue that just fired flashes, the next one is marked with an arrow, and Next beside GO names it. Right-click a cue to rename, move or delete it, or to choose what plays it.

GO, the big play button, fires the next cue and moves on, the way a theatre cue list works; Back steps the next cue up by one. Firing any cue moves GO on to the one after it. Stop glides leaves every moving control where it is.

Every cue's play button can be mapped like any other button. Right-click a cue, or click the small tag beside its play button, for MIDI Learn, Key Learn, OSC Learn and Control with, which takes a cord from another box such as one of Hands' gestures. The tag shows what plays the cue, or Map when nothing does yet. In the mapping lists a cue is called Play Cue 1, Play Cue 2 and so on, by its place in the list; move or delete a cue and its mappings follow it. GO, Back and Stop glides are mapped the same way.

Notes can also reach the Director through its MIDI inlet, which hears notes played inside the patch too, from a clip, a sequencer or Hands' gesture notes. Choose Learn Inlet Note on a cue, then play the note. One note fires one cue.

Firing a cue is playing, not editing, so it leaves no undo step; changing the cue list is undone like any other edit. Move a control by hand while a cue glides it and your hand takes over: the glide stops, and cues leave that control alone while you keep moving it. Rename a box and its cues follow it; delete it and its commands show as missing.

## Parameters

**Go** Fire the next cue.

**Back** Step the next cue back by one.

**Stop** Stop every glide where it is.

**View** Show the cues as a List or as Pads.

## Recipe

**Gestures that run the show** Cord Hands' MIDI outlet into a Director. Make a cue "Build" that glides a synth's Cutoff up over 8 seconds, a cue "Drop" that sets the tempo to 128 at once, and a cue "Calm" that recalls a Metapad snapshot. Choose Learn Inlet Note on each cue and hold the gesture that should fire it.

## Related Organisms

Hands, Setlist
