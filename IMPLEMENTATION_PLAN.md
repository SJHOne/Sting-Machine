# Sting Machine: implementation plan

**Status:** approved by Stephen and steps 1 to 5 built, and the manual, Help and About of 6, 2026-12-26. He on 0.1.0: "definite potential", "so far it is good", and the feedback matters for the crescendo. So 0.1.1 lets feedback swell right up to the landing (up to about 30 dB), shows the size, and has a Crescendo preset; installed, **to be tried**. Keep as loop (step 5) is in already. 0.2.1 has the rendered tape bench, with spools of tape on the shelf (Stephen asked for the hanging loops to go: never bring that shape back) (`art/bench.py` with Blender, then `art/pack.py`), installed, **to be tried**. 0.3.1 has cards, WAV files, manual, Help and About; and, since Stephen could not see how to get his own loops in, a click on an empty peg to choose a file, and drops anywhere in the window. The manual: `manual/build.py build/pictures`, its picture made by `plugin_tests picture build/pictures/window.png 1.8`. On GitHub since 2026-12-26: private repository `SJHOne/Sting-Machine`, draft release v0.3.1; Stephen publishes. Left: the Studio (7).

**Sources:** recordings and other people's words are kept outside the project, in `../Sting Machine Sources`, at Stephen's wish. Never commit them. The scripts in `trial/` read them there.

**Build and check:** `cmake -B build/full`, `cmake --build build/full --config Release`, `sh tests/check.sh`.

A VST3 instrument for growing stings, screams and rising floods out of short tape loops. Two feedback machines, each with a frequency shifter in its loop, and a shelf of loops to feed them.

**Stephen's choices:** trial 5 (noise, softened) "really good"; trial 8 (low buzz) has "good tonal elements too"; it should allow experiment; perhaps short tape loops on a shelf as seeds.

## What is known
- **Method,** from Mark Ayres's history quoted by [Sean Costello](https://valhalladsp.wordpress.com/2009/05/19/the-frequency-shifter-and-dr-who/). The rise: first notes reversed, shifted down with feedback, reversed again. The scream: a sliding, hard-edged oscillator tone, shifted down with heavy feedback.
- **Measured** from Stephen's recording: loop 148 ms; shift 90.3 c/s (scream) and about 50 (rise); both reach about 1,000 c/s after 3 s, where the tune begins.

## How it works
1. **The shelf.** Sixteen short loops, half a second or so each. Eight are ours, all calculated: noise burst, low buzz, gliding tone, organ note, struck metal, plucked string, voice, scraped wire. Eight are empty, for your own.
2. **Filling an empty place.** Drop a WAV on it, such as one dragged from Plucked Sound or Piano Scrape, and trim it. Or press **Keep as loop** to put the sting you have just made back on the shelf and feed it in again.
3. **Two machines, Rise and Scream.** Drag a loop on to a machine. Each takes two loops, A and B, with a **Blend** between them: that is how noise and buzz go together.
4. **Each machine has** Shift (c/s, up or down), Loop time, Feedback, Turns, Overload, Tone, Soften (how far the turns overlap), Level, and **Turn round**, which plays the result backwards.
5. **They meet on the key you play.** With **Aim** on, each loop is brought to the pitch from which its shifts lead to that note. With Aim off, loops go in just as they are.
6. **Landing.** The time from the start to the meeting, in seconds or in beats of the song. Both machines land together. Changing it changes the number of turns, not the character. A rise too steep to fit above silence is eased, so that it still lands.
7. **Haze:** plate and grit over both.

**Two ways to play**
- **Sting:** a key plays the whole thing. What is turned round has to be worked out before it can start, so it is made in the background after each change (aim: under a quarter of a second) and the next key uses it.
- **Hands on:** the machine runs live. Hold a loop's button to feed it in, and ride Shift and Feedback while it howls. Turn round does nothing here. A limiter keeps a runaway loop at a safe level.

**Also,** as in the other plugins: presets, cards to keep whole stings on, Drag as WAV, automation, Help with a PDF manual, About.

## The window
A tape bench, rendered in Blender: the shelf of small labelled loops along the top, two machines below with the loop running round their heads, and a trace that draws the rise and the scream crossing, as in the measured picture. Dragging the crossing point changes Landing. No maker's names.

## Steps
1. **Engine** (plain C++17, `dsp/`): shifter, loop, overload, aim, landing, blend, haze. Checked against trials 5 and 8 and the measurements.
2. **Loops:** the eight of ours, WAV loading and trimming.
3. **Plugin** with a plain window, both ways to play. *Stephen tries it in Cubase.*
4. **Window** and graphics. *Stephen tries it.*
5. **Cards, Keep as loop, WAV out, presets.**
6. **Manual, Help, About; README, private repository, draft release,** when asked.
7. **Studio:** a sting for its shelf, if wanted.

## Checks
- Fall of 90.3 c/s each turn, on time to 1 ms; the rise lands on the played note within 5 cents
- Steady loops never run away, at any setting; no clicks on fast changes; silence when stopped
- The same at 44.1, 48 and 96 kHz and any block size; state saved with own loops inside the song
- pluginval at strictness 10

## Limits and rules
- The recording is for measuring only: never bundled or committed. No theme notes in loops or presets; you can drop in your own.
- Not made or endorsed by the BBC. Free software, GNU AGPL 3.
- **Credit:** Ayres's account names Delia Derbyshire; other sources credit Brian Hodgson. The manual says both.

## To decide
- Which of trials 9 to 13 earn their place among our eight loops
- Name on the panel: Sting Machine, unless Stephen says otherwise
