# Sting Machine VST3

Screams, rises and howls, grown from short loops of tape. A scrap of sound goes round a loop with a frequency shifter in it, so at every turn its pitch moves a little and it climbs or falls like a staircase. Two such machines start far apart and meet on the note you play. No recordings are used: every sound is calculated, unless you put in your own.

![The tape bench, with a sting part of the way through](manual/images/window.jpg)

**[The manual (PDF)](manual/Sting%20Machine%20Manual.pdf)**

An early version. The plan is `IMPLEMENTATION_PLAN.md`.

- **The shelf:** eight loops of ours, and eight pegs for your own. Click an empty peg, or drop a sound file anywhere in the window.
- **The scream and the rise:** each takes two loops and has its own shift, loop time, feedback and overload. **Turn round** plays the tape backwards.
- **The landing:** set when they meet, in seconds or in beats of the song.
- **Two ways to play:** *Sting* plays a finished tape from one key. *Hands on* runs the loops live, while you turn the knobs.
- **Keep as loop** puts a sting back on the shelf, to feed in again. **Cards** keep whole stings, and **Drag as WAV** takes one to a track or a folder.

![The shelf](manual/images/shelf.jpg)

The method follows Mark Ayres's history of a famous sting made at the BBC Radiophonic Workshop in about 1970, [quoted by Sean Costello](https://valhalladsp.wordpress.com/2009/05/19/the-frequency-shifter-and-dr-who/). The settings come from measuring a recording, which is not here.

## Code
- `dsp/` the loops, the machines and the whole sting, plain C++17, no JUCE · `plugin/` JUCE 9 plugin and window
- `art/` the Blender script for the window's pictures. Blender is needed only to change them: `blender -b --factory-startup -P art/bench.py -- build/art`, then `python art/pack.py build/art` (needs Pillow)
- `manual/` the manual: `python manual/build.py` makes the PDF from `manual.html` (needs Pillow, pypdf, and Chrome or Edge)
- `release/` `Make release.bat` builds, tests, packs and uploads a draft release; with `-NoUpload` it stops at the zip
- `trial/` the first sketches of the sound, in Python. They need a recording that is not in git
- `tests/` engine, plugin and VST3 host tests; `trial` plays the approved sounds to WAV files

## Building
Visual Studio 2022 C++ tools with CMake. The first build downloads JUCE 9.0.7, unless `-DFETCHCONTENT_SOURCE_DIR_JUCE=` names a copy.

    cmake -S . -B build/full -G "Visual Studio 17 2022" -A x64
    cmake --build build/full --config Release --parallel
    sh tests/check.sh

The last needs pluginval in `tools/pluginval`, which is not in git. The plugin and a program that runs alone are in `build/full/StingMachine_artefacts/Release`.

## Licence
GNU AGPL, version 3: see `LICENSE` and `NOTICE`. An independent project, not made or endorsed by the BBC.
