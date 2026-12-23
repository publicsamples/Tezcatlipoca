# Tezcatlipoca JUCE task list

This is a working list for the JUCE transition; the HISE project remains in the repository. User DAW testing reports that the bulk of recording and playback checks pass; keep remaining issues visible as development continues. Items are not assertions that an existing feature is complete.

## 1. Recording and playback — current priority

- [ ] Test fixed per-lane record lengths and Visit with a static record selector: first capture, continuous recording, Replace, Overdub, Latch, arm/disarm, clear, and the global limit.
- [ ] DAW-test transport-triggered ramps: selected armed lanes now restart on transport start, including fixed captures and lanes held after Clear; automated coverage includes lanes 1 and 4 and Stack. Verify equal visits, tempos, block sizes, stop, seek and loop.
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

- [ ] Continue testing and refining the Tape buffer engine and tempo-based playback behaviour alongside the other engines.
- [x] Add initial tape playback with global dirt, quality and feedback, per-lane drift, motor glide and per-lane tempo divisions.
- [ ] DAW-test tape sound, feedback, tempo changes, engine transitions and CPU; refine the tape model.
- [ ] DAW-test Stretch Scrub (Signalsmith), including frozen and modulated position, transport lock, rapid movements, artifacts and CPU.
- [ ] DAW-test Granular Scan: per-lane tempo-synced traversal, position, pitch and grain size; evaluate reverse, transport jumps, sound and CPU.
- [ ] Refine and DAW-test the granular playback engine: shared per-lane pitch, grain size (sync or 1–800 ms) and position; shared density, grain cap, pan/detune spread and Hann/triangle windows. Evaluate take changes, engine transitions, sound and performance with all lanes.
- [x] Add an initial Signalsmith Stretch playback mode with independent per-lane pitch and speed.
- [ ] Test Stretch in a DAW, including transitions, reverse, loop boundaries, CPU use and very short takes; refine latency and artifacts. Verify tempo-fit behavior in a DAW and explore classic sampler-style character. DAC emulation can be a later update.

## 4. Modulation and effects

- [ ] DAW-test the rebuilt [modulation page](docs/modulation-design.md): four modulators, left/right navigation, waveform/table/step displays, tempo/trigger controls, and the scrolling eight-route matrix with fixed Add Route. Check envelope sources, transport, MIDI triggering and CPU.
- [ ] DAW-test per-route polarity/depth, right-click assignment and migration of existing record/playback/position-depth routes. Sliderpacks target the clicked lane; selector indicators are present. Add modulation indicators for the other controls and address the limitations recorded in the modulation design.
- [ ] Use the agreed musical divisions for time-based controls; syncable FX should offer sync on/off and a useful millisecond range. Reconcile legacy free-rate and sync parameters with the new behaviour.
- [ ] Complete two per-lane cloned FX stages, per-lane sliderpacks, shared controls and post-crossfade routing. Start with low/high/band-pass filters, Q and mix.
- [ ] Adapt suitable Quetzalcoatl and Adytum effects and modulators; evaluate the existing granular code for the playback engine.

## 5. Interface and release

- [ ] Bring the JUCE editor closer to the agreed fixed-aspect sketch, with touch-sized controls, per-lane visualisations, and clear arm/reverse states. The lower panels group Playback, Levels, Effects and Modulators.
- [ ] Refine input, recording, playback and FX sliderpacks, shared depth controls, drag-across editing, the oscilloscope and non-redundant labels/value displays; test tablet/touch behaviour.
- [ ] Add settings for standalone configuration, recording-memory limit and other confirmed preferences.
- [ ] Review GPL-3.0 and third-party dependencies, preserve HISE files during transition, and validate AU/VST3/standalone builds in supported hosts.

## 6. Current requested batch

- [ ] Refine selector buttons, prominent live scopes, sketch-style menus, button treatment and title tracking.
- [x] Replace the settings/preset overlay with a preset menu, Save button and Settings menu.
- [ ] Recheck single-row secondary playback/FX controls, knob size, Levels input-menu widths, and Normal-mode pack spacing in the host.
- [ ] Add the remaining FX from the supplied Quetzalcoatl code to the two lane FX stages. Stereo delay, BBD Delay, Reverse Delay, overdrive, bitcrusher, Reverb, Chorus, Flanger and Phaser are implemented; delay uses per-lane x4–1/64T tempo divisions or 1–6000 ms, shared feedback/mix and background buffer growth; DAW-test both slots and post-crossfade tails. Do not add compressor or limiter to the FX slots; the separate output limiter remains. DAW-test BBD and Reverse Delay, including long times, feedback, transitions and CPU. DAW-test Reverb, Chorus, Flanger and Phaser, including post-crossfade behavior, sync and modulation CPU. Skip parametric EQ, low/high shelves, spring reverb and granular delay.
- [x] Add per-lane pan and detune spread to non-granular playback; preserve per-grain spread in granular modes.
- [ ] DAW-test the new switchable stereo-linked output limiter and refine Stack gain staging.
- [ ] DAW-test the new Live Input Mix, Granular and delay-based Pitch Shift modes: startup delay, transitions, reverse/arm semantics, pitch artifacts, latency, host automation, feedback, tempo-synced pitch windows and eight-lane CPU. Pitch windows currently use the seven divisions from 1/16T to 1/64T so the live history remains bounded at 5 BPM.

## 7. User-reported issues and requested changes — 17 December

- [x] Add independent blue Live Input mute buttons and preserve recording arm states across mode switches. User confirmed the Live mute issue is resolved; automated tests cover audio, persistence and switching with Latch enabled.
- [ ] On hold for discussion: consider an alternative Latch behaviour that disarms lanes as Record Select modulation rises and re-arms them as it falls, without a new modulation destination. Decide how manual disarming, jumps and wraps should behave.
- [ ] DAW-test playback-button scopes in all engines: only selector-active lanes should show a scope, including overlaps and Stack. Automated checks cover Normal, Granular, Stretch, Tape and Stack.
- [ ] DAW-test modulation indicators on rotary controls and sliderpacks, including multiple routes, stepped controls and mode-dependent FX. The inner dots and ticks are implemented; automated tests cover effective route values and route removal.
- [ ] DAW-test the full synced Pitch division range in Tape, including 1/64T.
- [ ] DAW-test the two-pack Playback carousel and fixed secondary-control positions, including Speed, Playback Length and Position in Stretch Freeze. The carousel is implemented.
- [x] Restore the Grain Size sliderpack title in Granular mode.
- [x] Add bounded granular density compensation; user auditioned and confirmed it sounds good. Automated tests cover low, middle and high density at 4, 8, 16 and 32 grains.
- [x] Add Sine, Blackman and softly edged Gate grain windows; user auditioned and confirmed them. Automated tests cover zero-valued endpoints and finite output.
- [ ] DAW-test global Clear in Normal, Granular and Stretch, including all eight lanes, FX tails and re-recording while armed. Automated tests now cover these cases.
- [ ] DAW-test that the selected armed record lane starts after switching modes or clearing. Clear now restarts capture without requiring a selector or arm gesture; mode-switch behaviour still needs checking.

Dynamics are excluded from the per-lane FX section. This does not remove the separate output limiter or decide the previously discussed optional end-of-chain bus processing.

## 8. Fixed-length take request

- [ ] DAW-test restored per-lane record lengths and Finish Fixed Take: finish after leaving/disarming, restart on return during a take, wait for a return when the selector stays, Switch/Stack, Replace/Overdub and transport. Verify unavailable lengths are limited and the effective length is displayed as tempo changes. Automated checks cover the main capture cases.

## 9. Playback retrigger

- [ ] DAW-test optional playback retrigger across Switch, continuous crossfades and Stack; check rapid modulation, reverse, new takes and clicks. Automated tests cover free versus retrigger and keeping already-active Stack lanes running. Check Signalsmith startup latency and retrigger interaction with transport lock and Granular Scan position/freeze.

## 10. User-reported issues and requested changes — 18 December

- [x] Reset playback lane scopes when their buffers are cleared; automated test covers all lanes.
- [x] Match the Record Select modulation indicator colour to the record-arm buttons.
- [ ] Review the expanded control tooltips in Logic, including mode-dependent FX and sliderpacks. The optional Settings switch and one-second hover display are implemented.
- [ ] Visually verify table point position values while selecting/dragging and flat table segments in the DAW; both display changes are implemented.
- [x] Make unipolar the default for new modulation routes; saved bipolar routes retain their polarity.
- [ ] DAW-test Pitch Minimum limiting Pitch Depth in both semitone and synced modes, including inverted depth and modulation. The effective depth, displayed value and drag snapping now respect the minimum.
- [x] Colour the Pitch Minimum slider with the blue-green accent.
- [ ] DAW-test Free and Transport modulators through a Logic cycle wrap for all shapes, including Table and Steps. Automated tests cover a continuous-playing host loop jump; Transport still retriggers on playback start.
