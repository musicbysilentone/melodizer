# MELODIZER

A VST3 plugin (Windows + macOS) that reshapes a MIDI melody into a different mood:
**Dark, Happy, Melancholic, Epic, Hypnotic**.

Load a `.mid` clip, confirm its key, pick a mood and a scale family, and turn the main knob.
The processed melody plays in sync with your DAW (built-in preview sound and/or MIDI out),
and you can drag the result back into your DAW as a MIDI clip.

## Download

Built plugins are produced by GitHub Actions on every push:
**Actions → latest "Build MELODIZER" run → Artifacts** (`MELODIZER-Windows`, `MELODIZER-macOS`).
Each zip contains the VST3, a standalone app and `INSTALL.txt`.

## Build it yourself

Requires CMake 3.22+ and a C++17 compiler (Visual Studio 2022 / Xcode 14+).

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Melodizer_VST3 Melodizer_Standalone
```

JUCE 8 is downloaded automatically (or pass `-DJUCE_PATH=/path/to/JUCE`).
The VST3 ends up in `build/Melodizer_artefacts/Release/VST3/`.

Engine tests: `cmake --build build --target MelodizerTests && ctest --test-dir build -C Release`.

## Code layout

- `Source/Engine/` – the melody engine (key detection, scale mapping, the five moods). No JUCE dependency.
- `Source/PluginProcessor.*` – parameters, MIDI file loading, host-synced playback, preview synth, export.
- `Source/PluginEditor.cpp`, `Source/UI/` – the interface (EN/CZ).
- `tests/` – engine unit tests. `tools/Snapshot.cpp` – renders UI screenshots (dev only).

## Licence note

Built with [JUCE](https://juce.com) 8, which is available under AGPLv3 or a commercial JUCE licence.
If you plan to sell or distribute MELODIZER closed-source, you need a JUCE licence.
