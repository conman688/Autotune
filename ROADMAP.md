# Vocal tuning and effects roadmap

**Goal**

Build a native Logic Pro Audio Unit for Apple silicon that a beginner can use to clean up a vocal, then turn the same take into a hip-hop or electronic vocal texture. The first screen uses a familiar piano keyboard in an original layout.

[Development handoff and implementation plan](docs/DEVELOPMENT-HANDOFF.md)

## Current build · v0.1.2

The signed Apple silicon Audio Unit is built. It tunes a recorded vocal toward the notes you select on the dark piano keyboard. **Sung note** and **Target** show what it hears and where it is moving the pitch. **Tune Amount** controls correction strength, and **Retune Time** controls how quickly it responds. **Clear** turns tuning off, and **All notes** restores chromatic tuning.

The prototype reports about **8 ms** of processing delay for host compensation. The previous build added about **104 ms**. The time-domain shifter uses a short buffer for monitoring. Mono and stereo channel strips are supported, with stereo pitch tracking based on the center signal. [Build instructions and first-session steps](README.md)

- **v0.1.2 verified.** The installed AU passed Apple’s validator. The offscreen editor tests confirmed all three styles keep C–E–G selected and reopen with their saved settings. An isolated AU host restored C–E–G and a custom 73% amount directly from v0.1.1 state. [Style tests](Tests/TuningStyleTests.cpp)
- **Latency verified during style switches.** Impulses sent before and after a switch reached the output in 353 samples at 44.1 kHz, 384 at 48 kHz, and 768 at 96 kHz. The reported plug-in latency matched those measurements. [Style tests](Tests/TuningStyleTests.cpp)
- **Verified in Logic with v0.1.0 on December 12, 2026.** Played the stock recording *Peking Opera Vocal 12* on a soloed audio track. With C, E, and G enabled, the editor showed a sung B4 and a C5 target during playback. Saved, fully closed, and reopened the scratch project. The same three keys were enabled after reopening.
- **Tracking latency verified with v0.1.1.** An impulse reached the output after about 8 ms at 44.1, 48, and 96 kHz. The measured delay matched the latency reported to the host. Sustained-tone tests continued to reach the selected targets. The installed AU restored C–E–G and a 73% Tune Amount from v0.1.0 state.
- **Live vocal feedback.** The user tried v0.1.1 with their own voice in Logic and reported a clear improvement in monitoring feel over the previous build.
- **Same-take listening comparison.** Conor compared Vocal Tune and Logic’s stock Pitch Correction on the same sample of his voice and reported that they sounded nearly identical on that take. That sound is the baseline for the **Original** preset.
- **Recorded-vocal quality check.** Both builds processed the same recording in a separate AU host with C–E–G selected. Across 34 stable voiced windows, the median distance to the selected target was about 141 cents dry, 19 cents in v0.1.0, and 22 cents in v0.1.1. This was a single-clip check. Live monitoring and listening comparisons against Logic’s stock effect are part of milestone 2.

## One-click vocal styles

Choose a sound while the take plays. The preset changes the tuning and effects settings and keeps the piano keys you selected. **Original** recalls the v0.1.1 default sound at **85% Tune Amount and 35 ms Retune Time**. Tuning styles keep the short-delay tracking path. When creative presets arrive, **Texture Mix** lets you blend them behind the lead.

| Preset | What you’ll hear | Build stage and reference |
| --- | --- | --- |
| **Original** | The balanced correction in the build Conor tested. | Built in v0.1.2 at 85% and 35 ms. [Current settings](Source/PluginProcessor.h) |
| **Natural** | A lighter, slower correction intended to leave more vibrato and slides audible. A starting point for pop, R&B, and singer-songwriter vocals. | Built in v0.1.2 at 60% and 80 ms. [Antares tuning guide](https://www.antarestech.com/blog/beginners-guide-to-using-auto-tune) |
| **Rap** | Keep spoken syllables and consonants clear, with quick correction on the parts you sing. Useful for verses that move between speech and melody. | Milestone 2, after improving voiced-note detection. [Future’s engineer on tuning rap vocals](https://www.soundonsound.com/techniques/inside-track-future-draco) · [Melodyne consonant handling](https://helpcenter.celemony.com/M5/doc/melodyneStudio5/en/M5tour_NewInMelodyne5?env=sonar) |
| **Hard Tune** | Fast, obvious steps between notes for melodic rap, trap hooks, and stylized pop. | Built in v0.1.2 at 100% and 0 ms. [Antares tuning guide](https://www.antarestech.com/blog/beginners-guide-to-using-auto-tune) |
| **Dark Double** | A low-octave shadow with a darker tone and optional grit for ad-libs. | Milestone 3. [Waves hip-hop vocal effects](https://www.waves.com/ovox-vocal-resynthesis-free-hip-hop-preset-pack-tips) · [Soundtoys Little AlterBoy](https://www.soundtoys.com/product/little-alterboy/) |
| **Harmony Stack** | A wide backing stack built from the notes you clicked. Useful for R&B and pop choruses. | Milestone 3. [Waves OVox note mapping](https://www.waves.com/1lib/pdf/plugins/ovox-vocal-resynthesis.pdf#page=12) |
| **Vocal Choir** | One take becomes a close, synthetic choir. The lead can move freely while the choir holds the chord you chose on the piano. Change the selected chord during a held vowel to hear it move. | Milestone 3, using the harmony engine. Play chords over MIDI in milestone 5. [Chris Messina on the Bon Iver vocal setup](https://www.audiotechnology.com/features/bon-iver-ii) |
| **Hyperpop** | A bright, high-pitched double with exaggerated voice character. | Milestone 3. [Laura Les on pitched-up vocals](https://www.kerrang.com/100-gecs-laura-les-dylan-brady-10000-gecs-album-hyperpop-mememe-interview-cover-story/) · [iZotope hyperpop tutorial](https://www.youtube.com/watch?v=KCGHnM4aCIg) |
| **Electro** | A robotic vocoder voice that follows your selected notes and can sit under the lead. | Milestone 4, ahead of the rhythmic presets. [iZotope VocalSynth 2](https://www.izotope.com/products/vocalsynth) |
| **Chopped Freeze** | Hold a vowel and repeat or retune it on the beat for an EDM hook or transition. | Milestone 4. [Native Instruments vocal-chop guide](https://www.native-instruments.com/blogs/blog/vocal-chops) |

The first three presets use the existing Tune Amount and Retune Time controls. Manual adjustments can show **Custom settings**. The Rap button follows once the engine can reliably leave spoken sections alone. Older projects load their saved settings.

**Vocal Choir reference.** Bon Iver’s “Woods” layers Auto-Tuned vocal takes. On “715 – CR∑∑KS,” Chris Messina’s setup used Auto-Tune to feed a stable reference note into a MIDI-controlled Eventide H8000 and blended its harmonies with the lead. For Vocal Tune, the preset starts with a singer and the onscreen keys. Choose C, E, and G, hold a vowel, then change E to E♭ to hear the choir turn minor. **Texture Mix** controls the balance with the lead. [Analysis of “Woods”](https://ethnomusicologyreview.ucla.edu/content/lost-worlds-bon-iver-kanye-west-and-generic-environmentalisms) · [Messina’s recording interview](https://www.audiotechnology.com/features/bon-iver-ii)

## Planned creative workflow

1. Turn on **Harmony** to hear a chord voicing built automatically from the same keys. Blend it in with **Texture Mix**. At zero, you hear the tuned lead alone. A key or scale preset can populate the keyboard, and each key remains editable.
2. Try **Dark Double** on a rap ad-lib or **Chopped Freeze** on an electronic hook. The presets expose the controls that change the sound most. Advanced controls sit behind an expandable panel.
3. Switch **Harmony** to **Arp** to play the selected notes in sequence. Try freezing a sung vowel and cycling through C, E, and G at eighth-note speed. **Texture Mix** controls how much you hear behind the lead.

Each key applies across octaves. One selected key is enough to tune the lead. When harmony is available, clearing every key will also silence the generated voices.

## Interface direction

Conor selected the layout direction in the attached `autotune_ui_final_sliders_1797123475275.jpg` mockup. Use its pitch display above the piano and wide sliders beneath it as the reference for Vocal Tune’s own layout.

- **Use warm charcoal, coral, and soft lime.** Start with a graphite frame `#191B1E`, inset panels `#25282C`, and warm ivory text `#F3EEE4`. Use coral `#FF926E` for selected notes and active controls. Reserve soft lime `#D7E989` for the correction target. Warm ivory carries the sung pitch trace. Keep the selection underline, sung-note dot, and target outline distinct at a glance.
- **Keep the workflow in three rows.** Give the preset selector a prominent spot at the top so switching sounds is quick. Keep the clickable, labeled piano below the pitch readouts. Put **Tune Amount** and **Retune Time** in two wide horizontal sliders along the bottom, with visible values and large hit targets. Keep **All notes** and **Clear** beside the keyboard, and support visible keyboard focus throughout.
- **Add live feedback above the piano.** Use a short rolling view with the sung pitch as a continuous line and the target as a stepped guide. Show the distance from the sung pitch to the target in cents. Fit compact input and output meters around the main display while keeping enough room for the keys. Retain the current note readouts as a simple fallback when the trace is paused or hidden. Use detector data for display so the trace adds no lookahead to audio processing.
- **Expand as effects ship.** Keep **Original**, **Natural**, and **Hard Tune** one click away initially. Let the header selector hold the growing library as new presets arrive. Add **Texture Mix** to the main controls with the creative effects and put Glide and harmony voicing in an expandable panel. In Arp, the currently sounding key lights up on the beat.

## Milestones

| Milestone | Status | What you can do | Proof |
| --- | --- | --- | --- |
| **0. Project definition** | Complete | Review the scope, first-session workflow, and test criteria. | Roadmap and prototype checklist are in the repo. |
| **1. Logic prototype** | Playback and recall verified | Use the clickable piano, pitch display, and tuning controls on a vocal track. | AU validation passed. Recorded vocal playback and C–E–G recall passed in Logic. The beginner walkthrough is pending. |
| **2. Tuning styles** | First three styles built and installed. Listening and Rap pending. | Audition **Original**, **Natural**, and **Hard Tune**. Add **Rap** after improving consonant and voicing detection. A detailed mix mode and **Glide** are planned. | Automated tests passed for note preservation, recall, and latency. Compare the three styles by ear and check Rap on a verse that alternates speech and melody. |
| **3. Character and harmony** | Planned | Deliver **Dark Double**, **Harmony Stack**, **Vocal Choir**, and **Hyperpop**. Blend with **Texture Mix**, add **Drive** to the creative layer, and accept editable key suggestions from the backing track. | Compare the low and high doubles against the tuned lead, build a C–E–G stack using clicks alone, and move Vocal Choir from C major to C minor during one held vowel. Verify the lead stays intelligible and the join between chords is smooth. Confirm Drive affects only the creative layer and preset browsing keeps the selected notes. |
| **4. Electronic and rhythmic textures** | Planned | Deliver **Electro** first, then **Chopped Freeze**. Use the selected keys to voice the vocoder and use **Arp** to cycle through them on the beat. | Verify Electro follows the selected notes and blends with the lead. Freeze a vowel with Chopped Freeze and check that its C–E–G pattern stays in sync after a tempo change. |
| **5. Detailed editing and beta** | Planned | Fix individual notes and adjust drift, vibrato, timing, and formants. Add optional MIDI control to play custom **Vocal Choir** voicings. | Time a three-note repair against Flex Pitch. Check that MIDI chord changes reach the choir during a sustained note. Verify project recall, automation, and bounces in Logic, then run a beginner walkthrough. |

## Next verification

Conor handles vocal playback, live monitoring, and listening tests in Logic. Codex runs build and automated Audio Unit checks and gives Conor a short test checklist when feedback is needed.

- [ ] Have a beginner select C–E–G and identify the sung and target notes in Logic without coaching.
- [x] Compare Vocal Tune and Logic’s stock Pitch Correction on one matched vocal take. Conor reported that they sounded nearly identical.
- [ ] Compare how v0.1.1 and Logic Pitch Correction feel during live vocal monitoring on the same setup.
- [ ] Audition **Original**, **Natural**, and **Hard Tune** on the same take at matched levels. Listen for the difference in correction and for clicks or gaps as you switch. Save and reopen the project in Logic to check the style and selected notes.
- [ ] Prepare dry reference clips covering a rap verse, a sustained vocal with vibrato, and an electronic hook with slides. Capture Logic Pitch Correction renders and measure monitoring latency on the same interface and buffer settings.

The first listening comparison should use the same vocal takes, comparable correction strength, and matched playback levels. The performance target is fewer wrong-note snaps and audible artifacts, a preference for the natural result in blind comparisons, and monitoring latency comparable to Logic. These are testing targets.

## Feature references

- **Key suggestion and preset lock.** Suggest a key from a beat or backing track. Apply it only after confirmation and keep every piano key editable. Locking the keyboard keeps a custom selection through preset changes. [Antares AutoKey 2](https://www.antarestech.com/documentation/auto-key) · [Waves OVox note mapping and root lock](https://www.waves.com/1lib/pdf/plugins/ovox-vocal-resynthesis.pdf#page=12)
- **Clear consonants and independent glide.** Preserve breath and consonant sounds during pitch shifts. Let Glide set how a vocal travels between notes, while tuning speed sets how quickly it settles. [Celemony sibilant handling](https://helpcenter.celemony.com/M5/doc/melodyneStudio5/en/M5tour_NewInMelodyne5?env=sonar) · [Waves Tune Real-Time transition controls](https://www.waves.com/how-to-correct-vocal-pitch-more-naturally)
- **Drive, Arp, and vocoder.** Add warmth or distortion to the creative layer. Use the selected keys as a sequence in Arp or as the voicing for a synth-like vocoder preset. [Soundtoys Little AlterBoy](https://www.soundtoys.com/product/little-alterboy/) · [Waves OVox arpeggiator](https://www.waves.com/1lib/pdf/plugins/ovox-vocal-resynthesis.pdf#page=11) · [iZotope VocalSynth 2](https://www.izotope.com/products/vocalsynth)

[Prior research and Logic compatibility](reports/Most%20loved%20vocal%20tuning%20plugins.md)
