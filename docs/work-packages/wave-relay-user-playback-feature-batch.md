# Wave Relay User Playback Feature Batch Work Package

Status: planned work package  
Created: 2026-06-15  
Scope: next basic-release product feature batch after the completed Phase 0-17 safety and audit trail  
Execution rule: one milestone per future Codex task unless a human explicitly broadens scope

## 1. Purpose

This work package defines the next implementation batch needed to move Wave Relay from a headless/proof-shell state toward a basic user playback release.

The current repository already has:

- a Projucer-owned JUCE app and generated macOS project
- a thin callback host
- bounded prepared-source 1:1 and mono monitor playback paths
- always-visible meter handoff and display models
- source validation models
- playback preparation value models
- volume smoothing and bit-perfect/SRC status models
- read-only sidecar metadata parsing
- validation CSV diagnostics
- local qualification, production preflight, release hardening, release-gate, risk, and execution-rule audit scripts

The current repository does not yet have:

- a UI file/folder open workflow
- runtime user-file playback
- transport controls wired to a prepared source
- output-mode UI switching
- device-selection or device-reconfiguration UI
- expanded metadata tray UI
- path-based album-art image display
- local monitor proof from the app workflow
- virtual-device capture proof
- Dante route proof
- Sonic Sphere physical proof

This package covers only the missing basic user workflow and local proof setup. It must not add future roadmap features such as local web UI, UDP telemetry, playlists, solo/mute, waveform overview, LFE generation, custom SRC, custom transport, custom CoreAudio backend, or physical Sonic Sphere proof automation.

## 2. Product Outcome

At the end of this batch, Wave Relay should support a conservative basic playback workflow:

1. Open one interleaved WAV-family file.
2. Open one deterministic multi-mono folder.
3. Validate the selected source outside the audio callback.
4. Prepare a playback source outside the audio callback using approved JUCE patterns.
5. Play, pause, stop, and seek the prepared source.
6. Switch between 1:1 discrete and mono downmix output modes from the UI.
7. Select or reconfigure a Core Audio output device through a safe UI path.
8. Keep the 32-channel meter and mono downmix meter always visible.
9. Keep bit-perfect, SRC/not-bit-perfect, ignored-channel, insufficient-output, and hardware-proof warnings visible.
10. Show basic metadata plus an expanded read-only metadata tray.
11. Show album art from a sidecar path when safe, otherwise show a placeholder.
12. Produce local monitor and optional BlackHole/virtual-device evidence without overstating Dante or physical speaker proof.

## 3. Non-Negotiable Boundaries

- Do not connect arbitrary file I/O directly to the audio callback.
- Do not create, destroy, reset, or reconfigure readers, transports, buffering sources, resamplers, devices, or UI objects inside the callback.
- Do not add a custom file player, transport, decoder, resampler, ring buffer, lock-free queue, CoreAudio backend, metadata parser dependency, or telemetry transport.
- Do not add network features.
- Do not add hidden sample-rate conversion.
- Do not claim bit-perfect unless playback is 1:1, native-rate, unity-volume, and unmodified.
- Do not claim `Local-ready`, `Multichannel-ready`, `Dante-ready`, or `Speaker-proven` without the required evidence.
- Do not treat app meters, Core Audio visibility, BlackHole visibility, DVS visibility, or Dante Controller route state as physical speaker proof.
- Do not add production per-channel faders.
- Do not let sidecar metadata silently mutate routing.
- Do not treat `AudioFormatReaderSource`, `AudioTransportSource`, or `BufferingAudioSource` as callback-approved merely because they are JUCE classes; the exact callback-reachable chain must prove zero file I/O, zero blocking locks/waits, zero allocation/free, and safe lifetime handoff before runtime playback can be connected.
- Do not run broad user-facing folder scans on the message thread unless the milestone proves bounded responsiveness; use the background/preparation path before broad folder validation.

## 4. Required Reuse Decision For This Batch

Feature: user-facing source open, transport, output-mode, device-selection, metadata tray, and local proof workflow.  
Existing project pattern to search: `Source/ui/SourceValidation.*`, `Source/ui/PlaybackPreparation.*`, `Source/rt/PlaybackEngine.*`, `Source/ui/PlaybackStatusModel.*`, `Source/ui/MetadataSidecar.*`, `Source/ui/MeterDisplayModel.*`, `Source/ui/DeviceStatusModel.*`, `docs/rt/audio_surface_registry.md`, `docs/rt/thread_map.md`.  
JUCE pattern to search: `AudioFormatManager`, `AudioFormatReader`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `FileChooser`, `AudioDeviceManager`, `AudioDeviceSelectorComponent`, `AudioIODevice`, `AudioSource`, `PositionableAudioSource`, `ChangeListener`, `Timer`, `ImageFileFormat`, `ImageCache`.  
Realtime library index terms to search: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `JUCE`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `AudioBuffer`, `FloatVectorOperations`, `SmoothedValue`, `SRC`, `resampler`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `Sonic Sphere`, `metadata`, `JSON`, `XML`, `YAML`.  
Preferred approach: extend existing Wave Relay models and use JUCE source/device primitives first, with all file, folder, metadata, image, transport construction, buffering setup, seek preparation, and device reconfiguration outside the callback.  
Rejected approaches: custom decoder, custom transport, custom ring buffer, custom SRC, custom CoreAudio backend, callback file I/O, callback UI access, hidden remapping, hidden normalization, network proof, or physical speaker proof inference.  
License/dependency status: JUCE and Apple/macOS runtime APIs only for this batch; no new external runtime dependency without explicit approval and ADR.  
Callback reachability: only already-audited `PlaybackEngine` render paths may remain callback reachable until U3 records a hard source-handoff acceptance. Current ADRs do not approve direct callback use of file-backed `AudioFormatReaderSource`, `AudioTransportSource`, or `BufferingAudioSource` for user playback if they can perform file I/O, lock, allocate, or block. UI, validation, file choice, metadata, image, device enumeration, status formatting, and proof reporting remain outside callback.  
Preparation required outside callback: source selection, source validation, reader/source creation, buffering/transport setup, source lifetime ownership, sidecar discovery, metadata parsing, image path resolution, output-mode changes, active output count changes, device selection/reconfiguration, seek/reset preparation, proof report generation.  
Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, parsing, image decode, device enumeration/reconfiguration, reader construction/destruction, transport construction/destruction, resampler construction/destruction, status string formatting, report generation, networking, waits, sleeps, joins, and container resizing.  
Tests required: source-open tests, prepared-source lifetime tests, transport state tests, output-mode UI tests, device-selection model tests, metadata tray tests, album-art placeholder/path tests, responsiveness smoke, local monitor proof checklist, realtime guardrail, Debug build, and the matching objective gate evidence from `docs/testing/wave-relay-objective-audio-test-gate-plan.md`.  
Audit required before next milestone: each future milestone that touches runtime audio, source lifetime, callback reachability, device selection, or proof labels must update the registry, thread map if ownership changes, run callback-safety guardrails, and keep objective gate artifacts before moving on.

## 5. Thread Ownership Target

UI thread owns:

- file/folder chooser UI
- transport buttons and seek controls
- output-mode selector
- device selector UI
- metadata tray expansion state
- album-art display component
- warning display and proof-label display

Background or preparation path owns:

- potentially long source validation
- multi-mono folder scans
- sidecar discovery and parsing
- album-art path checks and image decode
- reader/source creation
- buffering/transport preparation
- seek/reset preparation if it could block

Audio thread owns only:

- the thin callback
- callback-reachable prepared source pull after audit
- bounded 1:1 and mono monitor routing
- master-gain smoothing
- bounded meter publication
- silence on stopped, blocked, missing-source, or underrun paths

Thread map rule:

- Update `docs/rt/thread_map.md` in the same task whenever a milestone changes ownership, source lifetime, callback reachability, device selection behavior, or proof responsibilities.

## 6. Objective Gate Mapping

Each milestone must call the matching objective gate plan when planning and closing the slice. Ordinary unit tests are not enough for callback-reaching work.

| Milestone | Required objective gate alignment |
| --- | --- |
| U1 Source Open UI Shell | Gate 6: source loading and validation, no playback yet. If U1 does not include broad folder validation, record that broad folder validation is deferred to U2. |
| U2 Background Preparation Path | Gate 7: playback preparation and buffer architecture, with added worker/cancel ownership evidence. |
| U3 Prepared JUCE Source Handoff Audit | Gate 7 hard callback-source acceptance before any file-backed source can be pulled by `PlaybackEngine`. |
| U4 Runtime Playback Connection | Gate 8 for 1:1 playback and Gate 10 for mono mode where the runtime connection touches mono downmix. |
| U5 Transport Controls | Gate 8 start/stop/seek stress and lifetime evidence. |
| U6 Output Mode UI | Gate 10 mono downmix truth and Gate 11 bit-perfect/SRC indicator truth. |
| U7 Device Selection UI | Gate 3 device facts plus non-callback device-selection/reconfiguration evidence. |
| U8 Expanded Metadata Tray And Album Art | Gate 12 metadata and sidecar read-only support. |
| U9 User Workflow Smoke And Responsiveness | Gate 13 UI composition and realtime-boundary evidence. |
| U10 Local Monitor And Virtual Capture Evidence | Release-gate/local qualification proof lanes; do not promote beyond `Local-ready` or `Virtual-device-proven` unless matching evidence exists. |

Registry rule:

- Every milestone must update `docs/rt/audio_surface_registry.md`. Update existing entries where possible; add a planned entry before introducing a new file playback component, transport, device-selection path, background worker, image decode path, proof workflow, or guardrail.

## 7. Milestone Plan

Execute one milestone per Codex task unless the human explicitly asks for a larger slice.

### Milestone U1: Source Open UI Shell

Purpose: add user-visible commands for opening a single WAV-family file and a multi-mono folder, without connecting playback.

Likely files:

- `Source/WaveRelayAudioComponent.*`
- `Source/ui/SourceValidation.*`
- `Source/ui/README.md`
- tests
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md` if ownership changes

Required behavior:

- Add separate open-file and open-folder UI actions.
- Use existing `SourceValidation` first.
- U1 may validate a selected single file on the UI side only if responsiveness remains bounded.
- U1 must not run broad multi-mono folder scans on the message thread. The folder action may select and summarize a folder, but broad folder validation must either be deferred to U2 or proven bounded with progress/cancel before it becomes user-facing.
- Show selected source summary, validation status, channel count, ignored-channel count, mono inclusion count, sample rate, bit depth/format category, and clear errors.
- Keep validation outside the callback.
- Do not connect validated sources to playback yet.

Tests to add:

- file-open model/state tests
- folder-open model/state tests
- invalid source status tests
- warning aggregation tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Stop conditions:

- File chooser or validation becomes callback reachable.
- UI freezes on broad folder scans without a progress/cancel plan.
- Invalid sources can reach playback preparation.
- Broad folder validation is added before the background/cancel ownership path exists.

### Milestone U2: Background Preparation Path

Purpose: prevent broad user validation and preparation from blocking the message thread before runtime playback is enabled. This milestone must land before broad multi-mono folder validation becomes user-facing.

Likely files:

- new or existing `Source/ui` preparation service files
- `Source/WaveRelayAudioComponent.*`
- tests
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`
- ADR if adding a worker ownership pattern

Required behavior:

- Define background/preparation ownership for source validation, sidecar discovery, album-art path checks, and source preparation.
- Keep UI state updates message-thread safe.
- Provide cancel/replace behavior when the user selects a new source while a previous source is preparing.
- Define progress or bounded-status behavior for broad folder scans.
- Do not add callback-reachable file playback yet.

Tests to add:

- source selection replacement/cancel tests
- preparation completion state tests
- stale preparation result ignored tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Stop conditions:

- Background work can mutate UI directly from a worker thread.
- Audio thread waits on preparation.
- Source lifetime is unclear.

### Milestone U3: Prepared JUCE Source Handoff Audit

Purpose: prove the exact source chain that may be pulled by `PlaybackEngine` before connecting user-file playback.

Likely files:

- `Source/ui/PlaybackPreparation.*`
- source ownership/handoff files
- tests
- `docs/rt/adr/`
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`

Required behavior:

- Choose the prepared source chain using JUCE first.
- Candidate chain must evaluate `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`, but evaluation is not approval.
- Direct callback use of `AudioFormatReaderSource`, `AudioTransportSource`, or `BufferingAudioSource` is rejected unless this milestone proves the exact use has zero callback file I/O, zero blocking locks/waits, zero allocation/free, no logging or formatting, bounded work, and safe lifetime handoff.
- Document source lifetime, buffering, seek, stop, underrun, and device-rate behavior.
- Prove no reader/source construction, destruction, buffer allocation, logging, UI calls, or status formatting occurs in the callback.
- Prove source replacement, stop, seek, underrun, device change, and app shutdown cannot race the audio thread.
- Record objective Gate 7 artifacts: preparation state transition table, underrun behavior report, callback ownership summary, and ADR link for the chosen architecture.
- Keep sample-rate mismatch behavior visible; do not add custom SRC.

Tests to add:

- prepared source lifetime tests
- seek/reset preparation tests
- underrun-to-silence tests where feasible
- callback-reachability audit test/scanner coverage
- callback allocation, lock/wait, file-I/O, and lifetime-race evidence for the exact chosen source chain

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh` if callback reachability changes

Stop conditions:

- Any selected source chain may perform callback file I/O, lock, allocate, block, destruct, or reconfigure without a proven guard.
- Source destruction can race the audio thread.
- SRC behavior is hidden or incorrect.
- U4 is requested before this hard source-handoff acceptance is complete.

### Milestone U4: Runtime Playback Connection

Purpose: connect validated/prepared user sources to existing 1:1 and mono monitor render paths.

Precondition: U3 must have accepted the exact callback-reachable source handoff. Do not start U4 with direct file-backed JUCE source pulls if U3 rejected or deferred them.

Likely files:

- `Source/WaveRelayAudioComponent.*`
- source handoff files
- `Source/rt/PlaybackEngine.*` only if the existing handoff is insufficient
- tests
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`
- ADR if callback behavior changes

Required behavior:

- Start from stopped/silent state.
- Connect a prepared source only after validation and preparation succeed.
- Use only the U3-accepted handoff path for callback-reachable source pulls.
- Keep source channels above 32 ignored in 1:1 mode and included in mono monitor when safe.
- Block 1:1 playback when active output capacity is insufficient.
- Publish silence for stopped, blocked, missing-source, or oversized-block paths.
- Keep meters visible and truthful.
- Record Gate 8 artifacts for 1:1 identity, above-32 ignore proof, insufficient-output block proof, and callback-safety status.

Tests to add:

- single-file playback handoff tests
- 32-channel playback handoff tests
- 33-plus source warning and mono inclusion tests
- insufficient-output block tests
- stopped/blocked silence tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`

Stop conditions:

- Playback can start from an invalid source.
- 1:1 routes above 32 channels.
- Above-32 channels disappear from mono monitor without documented reason.
- Any file I/O, parser, UI, or device query is callback reachable.
- Runtime playback uses a source class or handoff pattern that U3 did not explicitly accept.

### Milestone U5: Transport Controls

Purpose: add play, pause, stop, and seek UI for the prepared user source.

Likely files:

- `Source/WaveRelayAudioComponent.*`
- transport state/model files
- tests
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`

Required behavior:

- Add play, pause, stop, and seek controls.
- Disable transport controls until a source is valid and prepared.
- Seek preparation must happen outside the callback.
- Stop and source replacement must silence the callback safely.
- UI must show transport state without reading callback-owned mutable state unsafely.
- Record Gate 8 start/stop/seek stress and lifetime evidence.

Tests to add:

- transport state transition tests
- seek state tests
- source replacement while playing tests
- stop-to-silence tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Stop conditions:

- Seek reconfigures callback-reachable state in place without an outside-callback prepare step.
- UI can race source lifetime.
- Stop/pause leaves stale audio.

### Milestone U6: Output Mode UI

Purpose: add an explicit UI switch between 1:1 discrete and mono downmix modes.

Likely files:

- `Source/WaveRelayAudioComponent.*`
- `Source/ui/PlaybackStatusModel.*`
- tests
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md` if ownership changes

Required behavior:

- Provide an obvious `1:1 discrete` and `mono downmix` selection.
- Default to the safest current product posture defined by the PRD and current implementation.
- Mark mono downmix as not bit-perfect.
- Keep the downmix rule visible.
- Keep 32-channel and mono meters always visible in both modes.
- Never add stereo downmix.
- Record Gate 10 and Gate 11 truth-table artifacts for mono, bit-perfect, SRC, and non-unity volume states.

Tests to add:

- mode switch display tests
- bit-perfect truth-table tests
- mono downmix warning tests
- always-visible meter tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Stop conditions:

- Mode switch calls UI from the audio thread.
- Mono downmix is presented as bit-perfect.
- Stereo or hidden normalization appears.

### Milestone U7: Device Selection UI

Purpose: let the user select or reconfigure Core Audio output devices through a safe UI path.

Likely files:

- `Source/WaveRelayAudioComponent.*`
- `Source/ui/DeviceStatusModel.*`
- tests
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`
- ADR if direct CoreAudio stream inspection is added

Required behavior:

- Prefer JUCE `AudioDeviceManager` and JUCE device selector patterns first.
- Show device name, output channel count, sample rate, buffer size, and compatibility with selected output mode.
- Revalidate active output capacity after device changes.
- Stop or pause safely on device disappearance or incompatible selection.
- DVS and BlackHole remain visibility hints, not proof labels.
- Record Gate 3 device-fact artifacts and prove enumeration/reconfiguration remains outside the callback.

Tests to add:

- device-selection model tests
- insufficient-output state tests
- device-change warning tests
- DVS/BlackHole hint tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- built-in output appears
- any available external/Core Audio device appears
- BlackHole/DVS only if installed

Stop conditions:

- Device enumeration or reconfiguration is callback reachable.
- High-channel capability is inferred only from a device name.
- DVS visibility is promoted to Dante proof.

### Milestone U8: Expanded Metadata Tray And Album Art

Purpose: complete the basic release metadata surface without changing routing.

Likely files:

- `Source/WaveRelayAudioComponent.*`
- `Source/ui/MetadataSidecar.*`
- tests
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md` if ownership changes

Required behavior:

- Add an expandable full metadata tray.
- Show parsed sidecar fields, unknown-field count, channel labels, warnings, and raw-safe details where appropriate.
- Resolve album art paths relative to the sidecar folder.
- Decode images outside the callback and off the message thread unless a bounded cached decode path is proven. UI should show a placeholder first and update from a safe prepared image result.
- Show placeholder and warning for missing/unreadable art.
- Keep sidecar metadata read-only and display-only.
- Record Gate 12 metadata, parser/license, image/path, and routing non-mutation artifacts.

Tests to add:

- tray collapsed/expanded state tests
- channel-label display tests
- album-art path resolution tests
- missing/unreadable image placeholder tests
- routing non-mutation tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Stop conditions:

- Image decode becomes callback reachable.
- Image decode or path checks freeze the message thread.
- Sidecar channel mapping mutates production 1:1 routing.
- Parser dependency is added without review.

### Milestone U9: User Workflow Smoke And Responsiveness

Purpose: prove the UI workflow behaves as a usable single-window utility before proof gates.

Likely files:

- UI smoke scripts or docs
- tests
- `docs/testing/`
- `docs/rt/audio_surface_registry.md`

Required behavior:

- Define a repeatable manual smoke for open, validate, play, pause, stop, seek, mode switch, device switch, metadata expand/collapse, and report copy/export.
- Confirm UI remains responsive during load and playback.
- Confirm unsupported sources fail clearly and do not crash.
- Confirm warnings stay visible.
- Record Gate 13 UI state, smoke, visual/snapshot if available, and boundary audit artifacts.

Tests to add:

- UI smoke checklist or script if feasible
- unsupported source workflow tests
- warning visibility tests

Tests and guardrails to run:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- optional app launch smoke if available

Stop conditions:

- Workflow requires hidden state or developer-only setup.
- UI can start playback while preparation is still invalid.
- Warnings are hidden behind optional panels.

Completed U9 implementation note:

- Added `docs/testing/user-workflow-smoke.md` as the repeatable Gate 13 smoke checklist and current human-observed JSON-sidecar playback result.
- Extended `tests/ui/PlaybackWorkflowStateMachineTest.cpp` so unsupported single-file sources and mismatched multi-mono folders enter `InvalidSource`, reject Play/seek, and do not arm playback intent.
- Updated `AUD-025` in `docs/rt/audio_surface_registry.md` with the U9 Reuse Decision, callback boundary, test coverage, human-smoke evidence, and remaining manual proof lanes.
- Playback State Graph Compliance Note: U9 conforms to the canonical graph by preserving `InvalidSource` for failed preparation and by keeping rejected Play/seek outside the callback. The Markdown graph, YAML contract, guardrail, and ADR did not need updates because the implementation matches the existing graph.
- No runtime audio behavior, dependency, callback entry point, output device backend, decoder, source player, transport, parser, or report generator was added by this slice.

### Milestone U10: Local Monitor And Virtual Capture Evidence

Purpose: attach the first device-level evidence after the user workflow exists.

Likely files:

- `scripts/run_local_qualification.sh`
- `docs/testing/local-multichannel-qualification.md`
- generated qualification artifacts
- optional capture harness docs only unless explicitly approved
- `docs/rt/audio_surface_registry.md`

Required behavior:

- Run local monitor proof through the actual user workflow.
- Keep proof labels conservative.
- Record built-in output mono downmix evidence.
- If BlackHole 32/64 or equivalent is available, record virtual capture evidence for 1:1 routing.
- Do not claim Dante-ready without DVS/Dante Controller route evidence.
- Do not claim Speaker-proven without physical or trusted capture proof.
- Keep proof lanes separate: `Local-ready`, `Virtual-device-proven`, `Dante-visible`, `Dante-routed`, and `Speaker-proven` must not be collapsed.

Tests and guardrails to run:

- `scripts/run_local_qualification.sh`
- `scripts/run_release_gate_audit.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- select/open a known mono file
- play through built-in output in mono monitor mode
- switch to 1:1 with a suitable virtual 32-channel device only if available
- verify generated reports keep proof labels within evidence

Stop conditions:

- Local evidence claims physical output.
- Virtual capture is treated as Sonic Sphere proof.
- User workflow cannot reproduce the headless routing results.

Completed U10 implementation note:

- Updated `scripts/run_local_qualification.sh` to include the U9 user-workflow smoke artifact while keeping `Local-ready`, `Virtual-device-proven`, Dante routing, and speaker proof unclaimed until matching external evidence is attached.
- Updated `docs/testing/local-multichannel-qualification.md` to separate `Headless-buffer-proven`, `User-workflow-smoke-proven`, `Device-visible`, and `Virtual-device-capture-proven`.
- Updated release hardening and release-gate audit scripts so regenerated artifacts no longer claim the app lacks user-facing playback, output-mode, transport, or device-selection UI.
- Updated `AUD-026` in `docs/rt/audio_surface_registry.md` with the U10 Reuse Decision, callback boundary, proof-lane labels, and required external evidence.
- Playback State Graph Compliance Note: U10 conforms to the canonical graph by preserving conservative proof labels and by not using Core Audio visibility, BlackHole visibility, DVS visibility, app meters, or headless render proof as Dante route or physical speaker proof. The Markdown graph, YAML contract, guardrail, and ADR did not need updates because this slice matches the existing proof-label rules.
- No runtime audio behavior, callback entry point, capture engine, CoreAudio backend, Dante automation, route parser, source player, decoder, transport, SRC, or new dependency was added by this slice.

Post-U10 local monitor evidence note:

- Added `docs/testing/local-monitor-proof.md` after the human reported the prompted mono monitor test was ok.
- Updated qualification and release-gate scripts to surface `Local-monitor-human-reported` while still withholding public `Local-ready`, `Virtual-device-proven`, `Dante-ready`, and `Speaker-proven` labels without exact matching evidence.
- Added `scripts/record_local_monitor_proof.sh` so future local monitor passes can be captured with exact output device, app build, source file, output mode, expected result, observed result, and Git revision. The existing free-form proof remains marked incomplete until those exact fields are captured.

## 8. Expected Release-Gate Impact

This batch should move these release-gate rows from blocked toward pass or partial:

- mono WAV plays through built-in output
- stereo WAV plays through mono downmix
- multichannel WAV plays through mono downmix
- 32-channel WAV plays 1:1 to a 32+ channel Core Audio device
- source wider than 32 channels ignores above-32 in 1:1 and warns
- source wider than 32 channels contributes all readable channels to mono downmix when safe
- 32-file multi-mono folder plays 1:1 to a 32+ channel device
- any Core Audio output device can be selected
- output channel count is visible
- insufficient output channels block 1:1
- expanded metadata tray displays full sidecar details
- UI stays responsive during load/playback
- unsupported sources fail clearly and do not crash

This batch should not attempt to pass:

- Dante-ready proof
- Sonic Sphere Speaker-proven proof
- managed SRC compatibility playback
- future roadmap features after the basic release

## 9. Required Closeout For Every Milestone

Every future milestone in this package must report:

1. Files changed.
2. Registry entries added or updated.
3. Thread-map changes, or state that ownership did not change.
4. Reuse Decision summary.
5. JUCE classes or external libraries used.
6. Why no custom reinvention was introduced.
7. Real-time impact.
8. Callback-safety status.
9. Dependency/license status.
10. Tests run.
11. Guardrails run.
12. Build result.
13. Manual verification performed or still required.
14. Objective gate artifacts produced, or exact reason the gate is not applicable.
15. Any uncertainty or unverified assumptions.

## 10. Stop Conditions For The Whole Batch

Stop the batch and ask for human review if any of these happen:

- a callback-safety guardrail fails
- a source lifetime race is found
- a selected JUCE source/transport chain cannot be proven callback-safe enough for the chosen use
- device selection requires direct CoreAudio work beyond JUCE and no ADR exists
- sample-rate mismatch would play at the wrong speed or pitch
- a new dependency is needed
- file/folder scans are too slow or block UI without a worker plan
- proof labels would need to be promoted beyond actual evidence
- any milestone requires a custom transport, decoder, ring buffer, lock-free queue, SRC engine, CoreAudio backend, or parser dependency
- runtime playback would require direct callback use of file-backed `AudioFormatReaderSource`, `AudioTransportSource`, or `BufferingAudioSource` without U3 hard acceptance evidence

## 11. Suggested Next Task

Start with Milestone U1 only:

> Add a UI source-open shell for one WAV-family file and one deterministic multi-mono folder selection, using existing `SourceValidation` only for bounded file validation, showing validation results and warnings, without connecting playback or running broad folder scans on the message thread.

Do not combine U1 with runtime playback. Do not add broad folder validation until U2 owns background preparation and cancel/replace behavior. The playback connection depends on later source lifetime and prepared source handoff audits.
