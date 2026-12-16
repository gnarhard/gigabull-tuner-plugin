# Gigabull Tuner

![The tuner showing E2 in tune](docs/pictures/tuner-in-tune.png)

A chromatic tuner plugin for guitar and bass, styled after Gigabull (the band and the game). It builds as AAX (Pro Tools), AU, VST3 and a standalone app.

- **Pitch detection:** YIN with a 2 kHz low-pass, decimation and a full-rate refinement. Range 25 Hz (below a 5-string B0) to 1400 Hz. Tests hold it within 1 cent on clean tones and plucked strings.
- **Display:** note, octave, frequency, offset in cents, a 41-segment meter from -50 to +50 cents. A reading within 2 cents shows IN TUNE.
- **Controls:** reference pitch A4 from 430 to 450 Hz (double-click resets to 440) and a Mute switch for silent tuning. Audio passes through untouched otherwise.
- **Cost:** the audio thread only copies samples. Analysis runs on a background thread, and only while the plugin window is open.
- **Art:** the Gigabull Black and Accent fonts and the bull icon and pixel logo from gigabull_art and gigabull-game, with the G.N.A.R. colors from the game's theme.

## Build

Needs CMake 3.22+, a C++20 compiler and JUCE 8. Pass a local JUCE checkout, or leave it out and CMake downloads JUCE 8.0.10.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_SOURCE_DIR=/path/to/JUCE
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Formats by platform:

| Platform | Formats |
| --- | --- |
| macOS | AAX, AU, VST3, Standalone |
| Windows | AAX, VST3, Standalone |
| Linux | VST3, Standalone |

The built plugins are in `build/GigabullTuner_artefacts/Release/`. On macOS, Xcode is easiest: `cmake -B build -G Xcode`.

Tests:

- `GigabullTunerTests`: pitch detection, note math and the display smoothing, no JUCE needed.
- `GigabullTunerHostCheck`: loads the built VST3 the way a host does and checks the layouts, the parameters, pass-through, mute and saved state.
- `GigabullTunerEditorCheck`: plays plucked strings through the plugin in real time, checks what the window shows, and saves pictures of it. Run it with a folder for the pictures as its argument.

## Getting it into Pro Tools

Pro Tools loads only AAX, and a normal copy of Pro Tools loads only AAX plugins signed through PACE. JUCE 8 includes Avid's AAX SDK, so a macOS or Windows build makes `Gigabull Tuner.aaxplugin` with no separate download. What stays yours to do:

1. **Build on a Mac or Windows PC** (AAX cannot build on Linux).
2. **To test unsigned:** sign up as an Avid developer (free) and install the Pro Tools Developer build, which loads unsigned AAX plugins.
3. **To use it in your normal Pro Tools:** ask Avid for PACE signing tools. PACE sends a developer account and Eden/wraptool, and you need an iLok. Then sign the plugin, for example:
   `wraptool sign --verbose --account YOUR_PACE_ACCOUNT --wcguid YOUR_WRAP_GUID --signid "Developer ID Application: ..." --in "Gigabull Tuner.aaxplugin" --out "Gigabull Tuner.aaxplugin"`
4. **Install:** copy the `.aaxplugin` to `/Library/Application Support/Avid/Audio/Plug-Ins` (macOS) or `C:\Program Files\Common Files\Avid\Audio\Plug-Ins` (Windows), then insert it on a track. It shows under the plugin category Other.
5. **To give or sell it to anyone else:** sign Avid's AAX developer agreement. On macOS also sign the bundles with an Apple Developer ID and notarize them.

Other formats install to `~/Library/Audio/Plug-Ins/Components` (AU) and `~/Library/Audio/Plug-Ins/VST3` or `C:\Program Files\Common Files\VST3` (VST3).

## Notes

- **JUCE license:** JUCE is AGPLv3 or a paid license. Free personal use is fine. Releasing the plugin closed source needs a JUCE license (the free Personal tier covers small revenue).
- **Plugin ids:** manufacturer code `Gbul`, plugin code `GbTn`, bundle id `net.gigabull.tuner`. Change them in `CMakeLists.txt` before the first release if you want others: hosts key saved sessions on them.
- **Art:** only the band's own fonts and images are bundled. The third-party fonts in gigabull_art (Burn Rubber, DIN Pro, Seven Segment, Pixeboy) are left out.

## Layout

- `source/dsp/`: pitch detection, note math and display smoothing in plain C++.
- `source/plugin/`: the JUCE processor, background analysis thread, look and feel, and the window.
- `tests/`: the three test programs above.
- `assets/`: fonts, icon and logo.
