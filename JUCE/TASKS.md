# Tezcatlipoca JUCE task list

This is a working list for the JUCE transition; the HISE project remains in the repository. User DAW testing reports that the bulk of recording and playback checks pass; keep remaining issues visible as development continues. Items are not assertions that an existing feature is complete.

## 1. Recording and playback — current priority

- [ ] Test fixed per-lane record lengths and Visit with a static record selector: first capture, continuous recording, Replace, Overdub, Latch, arm/disarm, clear, and the global limit.
- [ ] Test a transport-triggered ramp at record position zero with all lanes armed: complete visits should be equal and lane 1 should not be held longer. Repeat at different tempos and block sizes, including transport start, stop, seek and loop.
- [ ] Test Switch and Stack with different arm combinations, modulator depths, source signals and record lengths. Confirm no unintended monitoring at fully wet and no lost or unexpected captures.
- [ ] Reproduce and resolve the reported apparent forward layer during reverse playback, now that recording has changed. Test with recognisable, non-periodic source audio and a fully wet mix.
- [ ] Test and refine record edges, loop boundaries, take changes, reversing and playback-length changes for clicks. Playback-length changes currently have no dedicated transition smoothing.
- [ ] Verify playback length is independent of capture, that Full restores the take, and that tempo changes, playback speed and reverse behave predictably.
- [ ] If needed after further testing, evaluate the [future recording memory settings](docs/recording-memory-settings.md). For now keep Max Record unchanged: the current implementation caps takes at 5, 10 or 30 seconds and starts a new take when the cap is reached.
- [ ] Review the current two-buffer capture model against expected live use, including its latency, memory use, and continued overdub behaviour. Audio is not monitored from an in-progress capture; the last completed take plays.
- [ ] Extend automated audio tests for the above and verify with Logic using real audio; document observed results and unresolved discrepancies.

## 2. Inputs, output and hosts

- [x] Verify sidechain audio passes through in Logic (confirmed by user).
- [ ] Confirm MIDI-trigger availability in Logic with the AU effect type.
- [ ] Show only host-enabled inputs, distinguish enabled buses from sources actually connected where the host permits, and test multiple stereo inputs in suitable hosts.
- [ ] Implement standalone device setup and selection of available hardware/virtual inputs per lane; test multi-input interfaces and MIDI.
- [ ] Review gain staging for Stack, overdub and multi-lane summing; consider an optional final bus compressor or limiter.

## 3. Playback engines

- [ ] Finish the normal buffer engine and tempo-based playback behaviour before adding new engines.
- [ ] Develop tape playback with global dirt/feedback and per-lane drift.
- [ ] DAW-test Granular Stretch: per-lane tempo-synced traversal, position and pitch with global grain size; evaluate reverse, transport jumps, sound and CPU.
- [ ] Refine and DAW-test the granular playback engine: shared per-lane pitch, grain size (sync or 1–800 ms) and position; shared density, grain cap, pan/detune spread and Hann/triangle windows. Evaluate take changes, engine transitions, sound and performance with all lanes.
- [x] Add an initial Signalsmith Stretch playback mode with independent per-lane pitch and speed.
- [ ] Test Stretch in a DAW, including transitions, reverse, loop boundaries, CPU use and very short takes; refine latency and artifacts. Verify tempo-fit behavior in a DAW and explore classic sampler-style character. DAC emulation can be a later update.

## 4. Modulation and effects

- [ ] Complete four routable modulators, their shape/pattern editors, routing, transport and MIDI note-on triggering, and envelope followers with source, attack, release and gain.
- [ ] Allow each modulation routing to select unipolar or bipolar behaviour for any supported destination, and show the resulting modulation position or range on the destination control. Keep the current record/playback mappings until this is designed and implemented.
- [ ] Use the agreed musical divisions for time-based controls; reconcile legacy free-rate and sync parameters with the new behaviour.
- [ ] Complete two per-lane cloned FX stages, per-lane sliderpacks, shared controls and pre/post playback crossfade routing. Start with low/high/band-pass filters, Q and mix.
- [ ] Adapt suitable Quetzalcoatl and Adytum effects and modulators; evaluate the existing granular code for the playback engine.

## 5. Interface and release

- [ ] Bring the JUCE editor closer to the agreed fixed-aspect sketch, with touch-sized controls, per-lane visualisations, and clear arm/reverse states. The lower panels now group Inputs, Playback, Modulators and Effects.
- [ ] Refine input, recording, playback and FX sliderpacks, shared depth controls, drag-across editing, the oscilloscope and non-redundant labels/value displays; test tablet/touch behaviour.
- [ ] Add settings for standalone configuration, FX pre/post crossfade, recording-memory limit and other confirmed preferences.
- [ ] Review GPL-3.0 and third-party dependencies, preserve HISE files during transition, and validate AU/VST3/standalone builds in supported hosts.
