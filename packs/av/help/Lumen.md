# Lumen

A shader compositor that paints the audio it hears and stacks video layers under it.

Cord audio into its two inlets and the scene draws to it; cord its video outlet into a VideoOut to see it, the way a synth needs a SoundOut to be heard. Scene takes a fragment shader file and reloads it whenever the file changes on disk; empty runs the built-in scene. Shaders read the audio as level, bands, beat, tempo, a waveform texture and a spectrum texture, and the scene's own controls show under Lumen's top row, each of the scene's groups in its own frame side by side, with arrows at the right edge to turn the page when they do not all fit, and every control by its own name: a scene folder's controls, an ISF file's inputs and the uniforms a plain shader declares for itself. A scene can also read the video layers beneath it and its own last frame, so it can work as a feedback effect: the bundled hallucination scene dreams over whatever you cord in. The four video inlets take VideoPlayer, VideoPad, CameraIn or VideoTrack layers, stacked bottom to top, with the scene floating over them by SceneOpacity and SceneBlend. Each layer's opacity and blend live on the organism that feeds it.

## Parameters

**Scene** The shader file to run: .frag, .fs, .glsl or .fsh. Empty runs the built-in scene, whose eight controls, rings, waves, petals, spin, zoom, hue, colour and flash, sit in one row, and edits to the file reload while it plays. Scenes can be written in the older shading language or the newer one, with switch, integer maths, texelFetch and textureSize. A scene can also be a folder holding main.glsl, with a scene.json for its controls, passes, pictures and transitions; an #include line finds its file beside the scene or in a lib folder in any folder above it, and transitions move every four bars, the stepped ones to their next value and the smooth ones gliding to a new place. A script.js beside main.glsl runs every frame: it reads the controls and the sound by name and sets the scene's values, and if it stops on an error a card names the scene and the error while the shader keeps drawing. A scene folder that draws on a picture draws on what is layered under Lumen through its video inlets, all of them as they stack, and treats an empty inlet as no picture. A scene that does not compile draws nothing, and a card names it with the first error; Copy on the card carries the whole log.

**Brightness** The overall output level of the scene.

**Speed** How fast the scene's own clock runs. 0 freezes it; 2 runs at double speed.

**Knob1** to **Knob4** Values a scene written for Humus reads by name, shown among its controls when it does. A patch saved before scenes had controls of their own keeps its scene's first four values on these knobs until Lumen's controls are shown.

**Control1** to **Control32** The scene's own controls, in the order the scene lists them: a fader, toggle, button or menu takes one, a pad two and a colour three, and a control past the thirty-second keeps its starting value. Choosing a scene sets them to the scene's own starting values. Each knob shows the value the scene reads, between the lowest and highest the scene gives it, and maps, learns and automates like any other. Random rolls them all but the press buttons, which stay where they are.

**SceneOpacity** How strongly the scene shows over the video layers beneath it.

**SceneBlend** Over lays the scene on top of the video layers. Add sums it with them, so the dark parts of the scene vanish and the bright parts glow.

## Recipe

**Audio-reactive overlay** Cord the master mix into both audio inlets and a VideoPlayer into the first video inlet. Leave Scene empty, set SceneBlend to Add and SceneOpacity to 0.5, then route a Follower from the kick onto Brightness so the scene flashes with the beat. Cord the outlet into a VideoOut and open it from the Video Outputs menu.

## Related Organisms

VideoPlayer, VideoMix, VideoOut
