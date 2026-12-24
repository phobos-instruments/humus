# Setlist

A live set of rows of parts, launched on the bar, each part at its own tempo.

Each row is usually a song and each column a part: drop files on a row, for drums, bass, chords, vocals or whole mixes, and the row plays them together in step. When you add a Setlist it asks how many rows and columns you want; change them later with Rows and Columns on the last line of its panel, even while it plays: the parts playing carry on. Click a slot or drop a file on it: the empty slots wait for a file, loaded ones play or stop one part, and the button at the end of a row launches the whole row; the square beside it stops the parts of that row that are playing, and the bar under a column stops the part playing in that column. Drag a loaded slot to another slot to move its file there, with its loop; dropped on a full slot the two swap places, and holding Alt as you let go copies it instead. A slot you start dragging does not start playing.

Each part keeps its own tempo: the tempo written in its file when there is one, otherwise the tempo Setlist hears in its beat when it loads, so parts at different tempos can share a row and all play in time. Parts of the same length in a row are taken as the parts of one song and share one tempo, so they never drift apart. A row's tempo is its first part's: right-click another part and choose Master Tempo to give the row that part's tempo instead. A loop up to 16 seconds long is cut where its hits fall: Setlist finds the tempo of its beat, starts it at its first sound and repeats the most whole beats that fit (1, 2, 4, 8, 16, 32 or 64), so a loop cut a little past its bar still plays in time. A loop cut exactly on its bars plays whole. Right-click a row's button to double or halve its tempo, when a fast break was heard at half its speed, to type one, or to go back to the detected tempo; a tempo you type is the one its Master Tempo part was made at. Every part plays at the patch's tempo. At another tempo chooses how: Keep pitch stretches it to the tempo, Like a record speeds it up or slows it down, as a record does when you push the pitch fader.

**Editing a loop** Right-click a slot and choose Edit loop... to see its file on a grid of bars and beats at its own tempo, with the part that repeats shaded. Loop 1 to 16 bars sets its length from where it starts; drag an edge to change it, or the middle to move it. Edges land on beats; hold Shift for quarter beats. Auto goes back to the loop Setlist found. Moving a loop while it plays dips for a few milliseconds instead of clicking.

**Tempo from** The patch, when you add a Setlist: rows play at the tempo the patch already has. Each row: launching a row moves the whole patch to that row's tempo, so every sequencer, delay and picture cued to the clock slows down or speeds up with it. Glide, in bars, then shows how long the move takes (0 jumps at once), and Next row comes in whether the next row waits for the tempo to arrive (After glide) or comes in at once with the tempo moving under it (Right away).

**Launch on** Where a click on a slot or a row starts: the next beat, the next bar, or every second or fourth bar. **When a row ends** Loop plays it again, Stop leaves silence, Next row launches the next row that has parts.

**Outputs** Mix only gives one stereo outlet with every row in it. Columns + Mix gives each column its own stereo outlet, for a mixer channel per part, with the Mix as the last pair. Changing Rows, Columns or Outputs keeps what is playing; cords to the Mix stay on it.

**Pad grid** Off until you choose a grid. Then Setlist grows a MIDI inlet and outlet: cord the controller's MIDI in and back out for its lights. The grid shows the set: dim pads are loaded parts, green pads play, a flashing green pad is about to come in and a flashing red one about to stop. A pad plays or stops one part, and the part joins its row where the row already is. The buttons down the right launch whole rows; while a row plays, they light up with how well every other row would follow it: green for a close tempo and a neighbouring key, yellow for one of the two, red for neither, white for the row playing. Across the top: At once, then 1, 2, 4, 8 and 16 bars for the tempo to move, then the pitch choice (blue to keep it, purple to let it change), then Stop. Put the grid in its programmer mode from its own settings; an older grid with rows of sixteen pads uses 16-wide grid. The pads reach the first eight rows and columns.

**Playing from pads and keys** Right-click a slot, a row button or a stop for MIDI Learn, OSC Learn, Key Learn and Control with: a pad, a key, a phone or another box can then play or stop it. A slot's menu also chooses its files or clears them.

**Driving other boxes** Setlist has no control pins. Right-click any knob, choose Control with, then Setlist: Song is the row playing, Launch jumps to 1 for a moment as each row comes in, and Glide is how far the tempo has moved. Song suits a knob that should sit in a place of its own for each row; Launch suits anything that should kick once as a row arrives.

Pressing a row while the transport is stopped starts it, and the row drops on the first beat.

## Parameters

**Song 1-16** Launch that row on the next launch line, as its button does.

**Play** One trigger per slot, numbered row then column (Play12 is row 1, column 2): it plays or stops that part on the next launch line, as clicking the slot does.

**LoopStart** Where each slot's loop starts, in beats of its own tempo from the start of its file, numbered row then column as Play is. Set it from Edit loop...

**LoopBeats** How many beats each slot's loop repeats. At 0 the slot plays the loop Setlist found in its file. A loop that runs past the end of the file plays silence there, so it keeps its length.

**Stop** Stop every part on the next launch line.

**StopRow 1-16** Stop the parts playing from that row on the next launch line, as the square beside its button does.

**StopColumn 1-8** Stop the part playing in that column on the next launch line, as the bar under it does.

**Tempo 1-16** The row's own tempo in BPM, set from the menu on its button: the tempo its Master Tempo part, and the parts of the same length, were made at. Leave it at 0 to use the tempo in the file or the one heard in it.

**TempoClip 1-16** Which part sets the row's tempo, chosen with Master Tempo: 0 for its first part, 1 to 8 for that column.

**Launch** Launch on: Beat, Bar, 2 bars or 4 bars.

**End** When a row ends: Loop, Stop or Next row.

**Follow** At another tempo: Keep pitch or Like a record.

**Lead** Tempo from: off is The patch, on is Each row.

**Glide** How many bars the tempo takes to reach the next row's: 0 (at once), 1, 2, 4, 8 or 16. Only with Tempo from Each row.

**Drop** Next row comes in: After glide or Right away. Only with Tempo from Each row.

**Controller** Pad grid: Off, 8x8 grid for grids that number their pads by row and column, or 16-wide grid for older grids with rows of sixteen.

**Level** The level of everything Setlist plays.

## Recipe

**Two songs, one glide** Set Tempo from to Each row, drop the parts of two songs on the first two rows, pick a glide of 4 bars and launch the first row. Launch the second while it plays: the tempo walks over four bars and the second song lands when it arrives.

**A part per channel** Set Outputs to Columns + Mix and cord each column into its own channel of a mixer: drums, bass and vocals each get their own fader and effects, and the Mix, last, can go to a recorder.

**A look for every song** Right-click a knob of a picture box, such as its colour, choose Control with, then Setlist, then Song: every row you launch moves the knob to a place of its own.

**A mash-up** Play the drums of one song with the vocals of another: click the drum slot of the first row and the vocal slot of the second. Each part keeps its row's place, so they stay in step at the patch's tempo.

## Related Organisms

VideoPad, Deck, Helix, Sampler
