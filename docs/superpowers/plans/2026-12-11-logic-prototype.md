# Logic prototype implementation plan

This plan records the v0.1.0 prototype. See the [development handoff](../../DEVELOPMENT-HANDOFF.md) for the current engine and upcoming work.

**Goal.** Run a native effect in Logic that audibly corrects a single vocal to notes selected on an onscreen piano.

**Architecture.** The real-time DSP detects a fundamental frequency and translates the selected pitch classes into a target note. The plug-in owns host parameters and state, and the editor reads pitch status without sharing mutable UI state with the audio callback.

**Tech stack.** C++17, CMake, JUCE 8, and Signalsmith Stretch.

**Spec.** [Roadmap milestone 1](../../../ROADMAP.md).

## Checklist

- [x] Built and signed an ARM64 AU with the macOS command-line SDK.
- [x] Verified C–E–G correction, irregular host blocks, silence, mono and stereo at 44.1 and 48 kHz, and equal-latency pass-through.
- [x] Wired pitch selection and tune amount to AU parameters. A separate Audio Unit host restored the settings to a new instance and verified the rendered pitch.
- [x] Built the piano UI with distinct selected, sung, and target note markers. Exercised the note buttons in an offscreen editor and inspected the rendered panel.
- [x] Installed the initial development build and passed Apple Audio Unit validation.
- [x] Played a recorded stock vocal in Logic and observed B4 as the sung note and C5 as the target. Saved and fully reopened the project, then confirmed only C, E, and G were enabled.
