# VideoOut

The window or display where the picture leaves the patch.

The video twin of SoundOut. Cord a Lumen composite, a VideoMix, a VideoFX or a bare VideoPlayer into its inlet and open its window with the screen button beside the Screen menu, from the Video Outputs submenu, or by right-clicking the organism. As a window it floats above the patcher while you work; sent to a display it goes borderless and fullscreen there. Several VideoOut organisms are several outputs, so the show can go to a projector while a preview mix stays on your own screen. Right-click the picture itself, in its window or fullscreen on a display, for Screen, Resolution and Scaling without going back to the patch.

## Parameters

**Screen** Where the picture goes. Window floats a resizable window you can move; Display 1, Display 2 or Display 3 takes over that attached display fullscreen, which is the projector setting.

**Fade** The master fader for the whole output. 0 is black; ride it from automation or a controller to fade the show out.

**Preview** Keeps the small preview in the organism's editor live while the output window is closed. Turn it off to spare the graphics work when you do not need it.

An output set to a display opens itself again when the patch is loaded, filling that display. The patch remembers the display by its size, so the output finds it again even when the displays are numbered differently, for example with a monitor plugged in ahead of the projector. When no display of that size is connected, or it is the screen Humus is on, the output opens in a window instead. Changing a display's resolution changes its size, so pick its Screen again afterwards. One left on Window does not reopen: there is nothing in the patch that says whether its window was open, only where it would go.

**OnTop** Keeps the output window above the other windows, so clicking back into the patch does not bury the picture. On by default; an output filling a display stays on top whatever this says.

**Scaling** How a picture of another shape is laid on the screen. Stretch pulls it out to the screen's edges, so an old 4:3 film looks wide and squashed; Fit shows all of it in its own shape, with black bars where it does not reach; Fill keeps its shape and covers the whole screen, cutting off what spills over. It applies to every video that reaches this output, through Lumen, VideoMix and VideoFX alike; a picture a shader draws already takes the screen's shape.

**Resolution** How many lines the picture is drawn with. Native, the default, draws it pixel for pixel at the size of the window or screen it is on, so a window you drag bigger or a 4K projector gets a finer picture and asks more of the graphics card. 2160p, 1440p, 1080p, 720p and 540p keep the shape of that window or screen and draw that many lines, stretched to fit: a lower one spares the graphics card when a heavy patch stutters on a big screen, a higher one draws more detail than the window shows. Everything that reaches this output is drawn at that size, shaders and effects included.

## Recipe

**Projector plus preview** Cord the Lumen outlet into two VideoOut organisms. Set one to Display 2 for the projector and leave the other on Window on your own screen with Preview on. Map Fade on the projector output to a fader so you can take the room to black without touching the mix.

## Related Organisms

Lumen, VideoMix, VideoPlayer
