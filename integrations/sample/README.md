# Sample

A small integration to learn from, written in Python. It makes a test tone for
a sound slot, describes a box, and fits the tempo to a length. Copy it to start
your own; `main.py` explains itself line by line.

## What you need

Python 3, which is on most computers already. If yours has none, get it from
[python.org](https://www.python.org/downloads/).

## Set it up in Humus

1. Open **Settings ▸ Integrations**, choose **Install from file...** and pick
   this integration's `.zip`. Read what the window says and press **Install**.
2. Press the switch at the right of its card to switch it on. Its card finds
   Python, or says **Choose where Python is**.

## Use it

- Right-click a sound slot and choose **Sample ▸ Make a test tone...**, pick a note, a
  length and a shape, and the tone lands in the slot. The level
  of the tone is under **Test tone** in **Settings ▸ Audio**, and in its gear.
- Right-click a box and choose **Sample ▸ Describe this box**: it says
  what the box is and how many controls it has.
- Right-click the canvas and choose **Sample ▸ Fit the tempo to a
  length...**: the tempo changes so that a number of bars lasts a number of
  seconds.

## Write your own from it

The guide's
[Write your own](https://humus.art/docs/guide/integrations#write-your-own)
says what an integration's `integration.json` holds and how Humus talks to its
program. `humus_integration.py` is the small library that speaks that
conversation for you.

From a source build of Humus, `hum integration check <folder>` says what is
wrong with a folder, and `hum integration run <folder> <command>` runs one of
its commands against a throwaway patch, without touching your own settings or
patches:

```
hum integration run integrations/sample make-tone
```

Give your integration a `README.md` like this one: Humus shows it from the
**Read me** button of its install window and of its **i**.
