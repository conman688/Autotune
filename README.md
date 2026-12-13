# Vocal Tune

Vocal Tune is an Apple silicon Audio Unit prototype for Logic Pro. It uses a single vocal track as input and tunes it toward the notes you select on the onscreen piano.

## Try it in Logic

1. Insert **Audio FX → Audio Units → Conor → Vocal Tune** on a vocal track.
2. Click **Clear**, then select **C**, **E**, and **G**. The selection applies across octaves. **All notes** restores chromatic tuning.
3. Play the vocal. **Sung note** shows the detected note, and **Target** shows the nearest allowed note. A dot marks the input on the keyboard and an outline marks the target.
4. Switch between **Original** for balanced correction, **Natural** for a lighter touch, and **Hard Tune** for fast snaps. Your piano selection stays in place.
5. Move **Tune Amount** toward 100% for stronger correction. Lower **Retune Time** for a quicker snap. Clear all notes or set Tune Amount to zero for delay-compensated pass-through.

Vocal Tune 0.1.2 supports live monitoring and playback of monophonic vocals. All three styles use the same roughly 8 ms of plug-in latency. Logic’s audio buffer and your interface contribute to the delay you hear. The effect supports mono and stereo channel strips, with pitch tracked from the center signal on stereo tracks. [Roadmap](ROADMAP.md) · [Development handoff](docs/DEVELOPMENT-HANDOFF.md)

## Build and test

On an Apple silicon Mac with the macOS SDK, Git, and CMake 3.24 or later, run:

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build/release --parallel
ctest --test-dir build/release --output-on-failure
```

CMake fetches the pinned JUCE source on the first build. The built bundle is **build/release/VocalTune_artefacts/Release/AU/Vocal Tune.component**. Install it in your user Audio Units folder and validate it:

```sh
mkdir -p "$HOME/Library/Audio/Plug-Ins/Components"
ditto "build/release/VocalTune_artefacts/Release/AU/Vocal Tune.component" \
  "$HOME/Library/Audio/Plug-Ins/Components/Vocal Tune.component"
auval -v aufx Vtun Conr
```

If Logic was running during installation, reopen it or rescan Vocal Tune in Plug-in Manager.
