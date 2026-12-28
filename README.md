# LNvox

Evens out a vocal so every word stays in front. One slider, zero latency.

LNvox is free and open source, with no paid version and no locked features. It works entirely offline: no account, no activation, no telemetry, no update check.

<img src="docs/screenshots/ui-2-main.png" width="240" alt="LNvox main screen">

## This is version 0.5

LNvox works, but it has not been tested on enough machines yet to be called 1.0. That will only happen once people have used it on many different computers, in many DAWs and with many voices and microphones.

| | Format | Tested so far |
|---|---|---|
| Windows 10 and 11 | VST3 | By hand in Fender Studio Pro on Windows 11, plus automatic validation |
| | CLAP | Automatic validation only |
| | Standalone app | Automatic tests only |
| macOS 11 and later | VST3, AU, CLAP, app | Automatic validation on Apple Silicon only. Not tried on Intel or in a DAW yet |
| Linux x86_64, Ubuntu 22.04 or later | VST3, LV2, CLAP, app | Automatic validation only. Not tried in a DAW yet |

## How it works

LNvox is a **compressor**: it turns the loud parts of a voice down and brings the quiet parts up, so the level moves less. Most compressors ask for a threshold, a ratio, an attack, a release and a make-up gain. Here one slider sets them together.

1. **Follow the voice.** LNvox tracks the peaks of the sound and holds each one for a few milliseconds. This way it follows the level of a low note, not the shape of its wave, and the note stays clean.
2. **Compress more as it gets louder.** There is no point where compression suddenly starts. Quiet words are hardly compressed and loud ones are held back more and more.
3. **Bring the level up.** Quiet sounds are raised by up to 24 dB, while a sound that already peaks at 0 dB stays at 0 dB. If the input does not clip, the output does not either.
4. **Let go at the right speed.** After a short peak, the level comes back in a few milliseconds. After a long note, it comes back over about half a second, which limits pumping.

LNvox reacts to each sample as it arrives, without looking ahead. That is why there is no latency. It adds no saturation and no equaliser on purpose, and in stereo both sides always move together.

## Mostly vibe coded

LNvox is mostly vibe coded: an AI wrote most of the code, while a human decided what it should do and tried it in a DAW. Automatic tests check the sound processing, the plugin and its interface, but they do not replace experienced eyes and ears. If you know audio code, your review is very welcome.

## Help make it better

LNvox is a collaborative project, and every Lnkhey plugin will be. You do not need to write code to take part: telling us how it behaves on your setup is the most useful thing you can do right now.

- **It works?** [Say so](../../issues/new/choose), with your system, your DAW and your microphone. That is how we get to 1.0.
- **Something is wrong?** [Report it](../../issues/new/choose), even if you are not sure it is a bug.
- **Something could be simpler or sound better?** [Suggest it](../../issues/new/choose).
- **You write code?** Read [CONTRIBUTING.md](CONTRIBUTING.md).

## Install

Download the file for your system from the [Releases page](../../releases).

- **Windows**: run the installer. It is not signed yet, so Windows may show a warning: choose *More info*, then *Run anyway*.
- **macOS**: open the package. It is not signed by Apple yet, so macOS will block it the first time: go to *System Settings > Privacy & Security* and choose *Open Anyway*.
- **Linux**: extract the archive and run `./install.sh`. It installs for your user only.

Then rescan plugins in your DAW and put LNvox on your vocal track. If you also remove noise, do it before LNvox: compression brings quiet sounds up, noise included.

## Use

1. Play the loudest part of the song.
2. Raise **Amount** until every word stays in front. Between 4 and 8 dB of compression on loud words is a good start.
3. If the voice starts to sound flat or the breaths get too loud, lower it.

Drag the white line up or down. The orange part hangs from it and shows how much the voice is being held back right now. It only reaches the bottom when the voice hits 0 dB.

The voice gets louder as you raise the slider, so set the track fader afterwards. To judge fairly, compare at the same volume.

Double-click to type a value, Alt+click to reset it.

In the standalone app, choose your microphone in **Audio settings**, put headphones on, then click **Turn input on**.

## Share projects

You can exchange projects with someone who has another version of LNvox, older or newer, on another system. Every setting that both versions know is kept.

- Use the same plugin format on both sides: a DAW treats VST3, AU, CLAP and LV2 as different plugins.
- A setting added in a newer version has no effect in an older one, but it is not lost when the project is saved again.

## Known limits

- It brings up everything that is quiet: breaths, room and background noise.
- The result depends on the recording level. A quiet recording needs a higher setting.
- On very low notes, below about 80 Hz, high settings add some distortion.
- It does not soften harsh "s" sounds.
- Made for a single voice, not for full mixes.

## Build

You need CMake 3.22 or later and a C++20 compiler: Visual Studio 2019, Xcode 16 or GCC 11, or later. JUCE and the CLAP libraries are downloaded on the first run.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The plugins end up in `build/LNvox_artefacts/Release`. On Linux, install the packages listed in [the build workflow](.github/workflows/build.yml) first.

The signal processing in `dsp/` does not depend on JUCE or on any plugin format.

## Licence

[GNU AGPL v3](LICENSE). You can use LNvox for any music, commercial or not. If you share a modified version, share its source code under the same licence.

LNvox is built with [JUCE](https://juce.com) and uses the [Inter](https://rsms.me/inter/) typeface. See [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt). VST and ASIO are trademarks of Steinberg Media Technologies GmbH.

The voices used to measure and tune the sound come from [vocadito](https://zenodo.org/records/5578807), licensed under CC BY 4.0. They are not included in this repository.
