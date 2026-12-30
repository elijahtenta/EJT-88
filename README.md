# EJT 88 0.1.3

EJT 88 is a vocal compressor for Logic Pro, by Elijah Tenta. It holds loud words back softly and lets go in two stages, the way optical compressors do.

Formats: Audio Unit (Logic, GarageBand), VST3 and a standalone app. Mac: Apple silicon and Intel, macOS 12 or later. Tracks: mono, mono to stereo, stereo. It adds no latency.

Version 0.1.0 was called COMPRESSOR. Songs saved with it open with EJT 88, because the plugin's codes and settings are the same. The first time EJT 88 opens, it copies the presets saved under the old name into its own folder. Only one of the two may be installed, so the installer takes COMPRESSOR.component out of the folder it installs to; when you build it yourself, move it out by hand.

## Start here

Play the vocal and press **MATCH MY VOICE** once. It listens to the last ten seconds or so, sets the threshold for that voice and turns AUTO GAIN on. From then on every preset fits the voice, however loud it was recorded.

## Knobs

| Knob | What it does |
|---|---|
| THRESHOLD | How loud a word has to be before it is held back |
| RATIO | How firmly: at 4 : 1, 10 dB too loud comes out 2.5 dB too loud |
| ATTACK | How long it takes to grab, in real milliseconds |
| RELEASE | How long it takes to let go |
| GAIN | Louder or softer afterwards. With AUTO GAIN on it adds to that |
| LOW CUT | Keeps rumble and pops from pushing the voice down. It changes what the compressor hears, not the voice |
| SMOOTH | Holds back harsh S sounds, more so when the compressor works hard |
| TUBE | Warm overtones |
| MIX | Blends the untouched voice back in |

## Speed

- **QUICK:** 1 ms in and 50 ms out. ATTACK and RELEASE rest.
- **MANUAL:** ATTACK and RELEASE as they stand.
- **TWO STAGE:** always grabs fast. Short peaks let go fast, long notes let go at your RELEASE. ATTACK sets how long a peak has to last to count as long.

In all three it lets go more slowly towards the end and after long hard work, as an optical cell does.

## The screen

The large figure is the deepest reduction of the last moment, held long enough to read. The picture shows the last seconds: solid squares are what is left, small dots are what was taken off, and the arrow is the threshold. The bar under it moves with the voice, and the single segment that stays behind marks the same peak as the large figure. IN and OUT are the levels. Turn a knob and its value shows in small letters.

SIDE CHAIN listens to the track chosen in Logic's Side Chain menu instead, for example to make a beat step back while the voice sings ("Bus / Duck under the voice").

27 presets in folders. Yours: preset menu > My presets > Save as new preset. Each is a small file in `~/Library/Audio/Presets/Feedem Music Inc/EJT 88`; send the file to share it.

## Build

On a Mac with Xcode (opened once), CMake and internet: `./build-installer.sh` makes the installer DMG in Downloads without touching what is installed. To build and install for yourself:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
auval -v aufx Cmpr Eltn
```

Offline tests: add `-DPLUGIN_TESTS=ON`, then run SoundTests, WindowTests and PictureTests (the window's colours).

The sound is original code in `Source/Compressor.*`, the screen in `Source/Screen.*`. The two pictures of the window in `Assets` are original 3D renders made for this plugin: `window-off.jpg` with everything off, `window-lit.jpg` with everything lit and the screen dark. JUCE 8.0.10 is used under its own licence, see https://juce.com/get-juce/. Typefaces: Chakra Petch, Michroma and DSEG, SIL Open Font License.

## Changes in 0.1.3

- The window shows its real colours on a Mac at every size. Until 0.1.2, red and blue were swapped in the window's pictures there, unless the window was exactly as large as they are.
- The sound, layout, controls and settings are the same, and songs open as they were.
