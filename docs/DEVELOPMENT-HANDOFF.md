# Vocal Tune development handoff

## Start here

Vocal Tune is an Apple silicon Audio Unit effect for Logic Pro. Conor should be able to insert it on a single vocal track, click the notes on a piano, and audition a sound while the take loops. The lead should handle routine correction as well as the v0.1.1 baseline. The next releases add performable vocal textures for hip-hop and electronic production, starting with a low double and a chord-driven choir. [Product roadmap](../ROADMAP.md)

The project remote is `conman688/Autotune`. From the checkout, read local repository instructions, then run `git status --short --branch` and preserve changes already in progress. Keep the user’s division of testing in place. Conor handles vocal playback, live monitoring, and listening in Logic. Use generated signals, offscreen editor tests, and an isolated AU host for automated proof. [GitHub repository](https://github.com/conman688/Autotune)

The first style build is v0.1.2. **Original** is 85% Tune Amount and 35 ms Retune Time, matching the v0.1.1 defaults Conor compared with Logic Pitch Correction on one vocal take. **Natural** is 60% and 80 ms. **Hard Tune** is 100% and 0 ms. These settings are initial listening-test candidates. Conor’s comparison established a useful baseline for one take. Broader claims about tracking and sound quality require additional listening and measurements.

**Next coding task.** Reproduce the current tracker’s behavior on a synthetic phrase that alternates an off-pitch vowel, noise bursts, and silence. Work in `PitchEngine` and `PitchEngineTests`. Measure when the detector assigns and clears a target. Then prototype an internal voicing confidence for Rap using that fixture. Keep the existing style behavior and latency tests passing. This work can start while Conor auditions v0.1.2. Use the listening feedback before settling the defaults for Rap or adjusting the three existing buttons.

## Code map and data flow

| Layer | Where to start | Responsibility |
| --- | --- | --- |
| Build and AU wrapper | [CMakeLists.txt](../CMakeLists.txt) | C++17, pinned JUCE 8, ARM64 Audio Unit, post-link ad-hoc signing, and CTest. The AU effect uses bundle ID `com.conman688.vocaltune` and codes `aufx Vtun Conr`. |
| Host state and audio callback | [PluginProcessor.h](../Source/PluginProcessor.h) · [PluginProcessor.cpp](../Source/PluginProcessor.cpp) | `VocalTuneProcessor` owns APVTS, caches raw parameter pointers, sets up the engine, reports latency, and publishes sung and target notes in a packed atomic. It reads the note mask, amount, and speed on the audio thread. |
| Pitch tracking and lead rendering | [PitchEngine.h](../Source/PitchEngine.h) · [PitchEngine.cpp](../Source/PitchEngine.cpp) | JUCE-independent DSP. It decimates the mono or stereo-center signal, estimates pitch using a YIN-style difference function, targets an allowed pitch class, and smooths the correction. A pair of crossfaded read positions in the delay line shifts the pitch. |
| Editor | [PluginEditor.h](../Source/PluginEditor.h) · [PluginEditor.cpp](../Source/PluginEditor.cpp) | Clickable 12-note keyboard, one-click style buttons, two attached sliders, and pitch readouts. It polls the processor at 30 Hz. Each selected, sung, and target state has its own visual marker. |
| Verification | [PitchEngineTests.cpp](../Tests/PitchEngineTests.cpp) · [TuningStyleTests.cpp](../Tests/TuningStyleTests.cpp) | Generated-audio tests cover pitch targeting and latency. Offscreen processor and editor tests exercise style selection, notes, state recall, and impulses crossing a style change. |

For editor work, follow the [selected interface direction](../ROADMAP.md#interface-direction). The first visual pass uses a warm charcoal, coral, and soft lime palette around the piano and two wide sliders. Pitch history and metering can follow as display features fed by the processor.

Audio flows from `processBlock` through `render` to `PitchEngine::process`. `prepareToPlay` sizes the buffers and sets the host’s latency. `processBlockBypassed` sends audio through the same delay path with correction disabled. The editor writes via host parameter notifications. It reads pitch display values through the processor and never accesses the engine’s working buffers.

### Contracts to preserve

- **Latency.** In tracking mode, keep the effective onset and reported latency at `round(sampleRate * 0.008)` samples. At 44.1, 48, and 96 kHz that is 353, 384, and 768 samples. Retune Time sets how quickly pitch correction settles. In-session style changes should leave the delay line running, keep the currently reported latency, and preserve audio already in flight. Check active sustained phrases for pops or gaps as well as measuring isolated impulses. If a later process requires more lookahead, reserve it for an explicitly chosen mixing or offline workflow. Keep the live path available and avoid a host latency change during a preset click.
- **State.** JUCE serializes APVTS as XML with root `VocalTune`. `allowedNotes` is a 12-bit mask in the integer range 0–4095, with C at bit 0 and B at bit 11. `tuneAmount` is 0–100 percent and `retuneSpeed` is 0–160 ms with a skewed host range. Preserve these IDs, ranges, meanings, and the AU identity when adding parameters. Host API values can be normalized. `145 / 4095` is the normalized C–E–G mask in the current AU wrapper. Use JUCE range conversion for skewed values.
- **Styles and recall.** The three current styles write only amount and speed through JUCE parameter gestures. A style button highlights when both saved values match. A manual adjustment or host automation can result in **Custom settings**. Opening the editor or loading a state must respect the saved values. A future explicit creative mode should have its own stable parameter with the v0.1.x lead path as the default for older saves. Store the actual editable controls in state so a future factory preset change cannot silently change an existing project.
- **Keyboard behavior.** Each pitch class is allowed across octaves. Empty selection leaves the lead passing through at the same delay. All notes gives chromatic correction. The lead continues to target the nearest allowed note. Creative harmony can interpret a subset as a chord or palette. Keep that interpretation out of the lead’s pitch targeting and keep the mask intact through style and mix changes.
- **Real-time safety.** Size delay lines and allocate voice storage in `prepare`. Keep allocations, locks, GUI calls, logging, file access, and state serialization outside audio processing. Reset only through the engine lifecycle. Use bounded ramps for gain changes. When adding several interdependent controls, read a consistent block-level setting in the processor and keep JUCE dependencies out of the DSP module.

## Implementation order

### 1. Finish the first style release and establish listening baselines

1. Run the automated checks and Apple AU validation. Verify a saved v0.1.1 state with C–E–G and custom tuning values restores into v0.1.2. Exercise both transitions between styles and clean starts at each style.
2. Have Conor loop the same vocal and switch among the three buttons while playing. **Original** should recall the familiar correction, **Natural** should retain more slides and vibrato, and **Hard Tune** should produce clear stepped transitions. Watch for a click, gap, or change in live monitoring delay. Check what the piano and the sliders show after save and reopen. Float-level preset changes can be revised after this audition while preserving already saved parameter values.
3. Record the outcome in the roadmap. Build a reference set when Conor has suitable takes. Use a verse alternating speech and melody, a sustained vocal with vibrato, and a hook with long slides. Compare with the stock Logic effect using the same source and buffer setup and matched output levels. Track voiced pitch error, wrong targets, voice recovery after silence, and audible artifacts separately.

### 2. Improve voicing and add Rap

1. Start in `PitchEngine::detectMidiPitch` and `updateCorrection`. Detection currently uses an energy gate and a periodicity threshold. Expose an internal periodicity or confidence estimate sourced from its existing analysis, then measure when the current detector misclassifies noise, breath, fricatives, or plosives. Keep the present Original behavior reproducible during the experiment.
2. Add a Rap path that backs off on unreliable or unvoiced input, preserves the delayed dry consonant, and quickly reacquires a sung vowel. Ramp the transitions to avoid chopping syllables. Test on generated voiced-to-noise transitions, then give Conor the same verse in Original and Rap.
3. Give Rap an explicit saved mode only when it has behavior beyond amount and speed. Keep the two current controls and keyboard as the beginner workflow. Prototype Glide and detailed mixing controls after the lead tracking and voicing behavior is stable.

**Exit criteria.** On mixed speech and singing, Rap produces fewer wrong-note snaps during speech, locks onto sung notes, preserves consonant timing, and stays within the tracking latency contract.

### 3. Add doubles and harmony in a parallel branch

1. Start with one fixed low voice for **Dark Double**. Feed it from the shared tracking analysis, with a separately allocated shifter state and its own wet gain. Keep the original tuned lead available, and make **Texture Mix** at zero reproduce it. Validate octave shifts and stable stereo routing before adding character EQ or grit. Prototype alternative DSP only if the short tracking shifter cannot handle large intervals cleanly.
2. Expand to a small, bounded set of voices for **Harmony Stack** and **Vocal Choir**. Begin with three voices and C–E–G. From the selected pitch classes, choose notes near the lead in a defined register. For chord changes, prefer the closest available pitches to the existing voices and ramp fading/reassigned voices. Handle one note, two notes, dense sets, and an empty keyboard explicitly. With all notes selected, keep the lead chromatic and ask the user to choose a smaller harmony set if a usable chord cannot be inferred. Avoid guessing a tonic from a mask that permits several roots.
3. Distinguish Stack as backing voices around a tuned lead and Choir as a stable chord under a more freely moving lead. The first Choir workflow is click C, E, G, hold a vowel, then switch E to E♭. Confirm the common voices stay steady and the changed voice moves smoothly. Add MIDI chords as a later input to that same voicing logic.
4. Reuse the double for a high voice in **Hyperpop**. Add genuine independent formant control only after measuring its quality and delay. Add **Drive** to the creative branch and check that the lead and zero-mix render remain clean. Add key and scale presets and editable backing-track key suggestions as separate user actions that populate the same piano mask.

**Exit criteria.** Voice count and processing cost are bounded, a chord change has no dropouts or level spike, an empty mask silences generated harmonies, and the lead keeps its delay and saved notes. Check long vowels, syllable attacks, mono and stereo, and low and high voices. Conor auditions all four sounds at matched levels. [Vocal Choir reference and related presets](../ROADMAP.md#one-click-vocal-styles)

### 4. Build electronic and rhythmic effects

1. Implement **Electro** with a generated carrier voiced from the selected notes and a vocal-driven envelope or filter bank. Start with one playable robotic sound and Texture Mix. Test consonant intelligibility and confirm the carrier updates smoothly when notes change.
2. Implement **Chopped Freeze** with a bounded preallocated capture buffer, an explicit capture trigger, and short fades at loop boundaries. Freeze the vocal itself. Add **Arp** as a separate way of walking the same selected pitch classes in order.
3. Read BPM and musical position from the JUCE host playhead on the audio thread. Define behavior when transport stops, position jumps, playback loops, tempo changes, or the host omits timing. Start with a fixed eighth-note pattern and test at two tempos before adding divisions or patterns. Document the fallback when the clock is unavailable.

**Exit criteria.** One audition moves from Electro to Freeze using the same piano selection. Repeats follow Logic’s beat after a tempo change, bypass and transport jumps clear or retain effect state according to the chosen behavior, and the lead remains aligned.

### 5. Scope detailed editing and beta

Validate MIDI-controlled Choir chords in Logic before expanding to multi-format support. Prototype the host workflow for individual-note editing, drift, vibrato, timing, and formants. Evaluate recording a pitch trace inside the AU and deeper host integration as separate implementation choices. Compare a three-note repair with Flex Pitch before committing to an editor architecture. For beta, expand project recall coverage to automation, multiple instances, bounces, mono and stereo tracks, and older saves. Run a beginner walkthrough in which the user chooses notes and auditions a style without coaching.

## Build, verify, and deliver

Use the macOS SDK and CMake 3.24 or later. For a fresh checkout, use the Release ARM64 commands in the README. On this Mac the existing local build and CMake binaries are in ignored `build/` paths. The test targets are independent of Logic and use synthetic audio. [Build and install commands](../README.md#build-and-test)

```sh
cmake --build build/release --parallel
ctest --test-dir build/release --output-on-failure
codesign --verify --strict 'build/release/VocalTune_artefacts/Release/AU/Vocal Tune.component'
```

Before updating an installed AU, check its version and the staged bundle’s identity and signature. Preserve the prior bundle for rollback. Validate with `auval -v aufx Vtun Conr` and verify the printed version, since the component registry can briefly report the previous build. Leave Logic’s transport and projects under Conor’s control. If a build needs a rescan or reopen, tell Conor which version to look for in Plug-in Manager.

For changes to rendering or mode switches, check latency and audio continuity across realistic host block sizes at 44.1, 48, and 96 kHz. Verify saved settings and piano notes with a fresh instance, and use a previous-version fixture when the state changes. For a user-facing change, update the roadmap with the version, completed checks, and the exact listening question that remains. Keep private vocals, scratch projects, build products, and installed bundles out of source control.
