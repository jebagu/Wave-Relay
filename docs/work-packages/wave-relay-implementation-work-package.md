# Wave Relay Implementation Work Package

Status: planned work package  
Created: 2026-06-13  
Scope: slow, safe, methodical implementation plan only  
Execution rule: one milestone per future Codex task unless a human explicitly broadens scope

## 1. Overview

Wave Relay is a macOS JUCE utility for WAV-family playback, Core Audio output selection, always-visible metering, safe mono monitoring, and production-oriented 31-channel output checks.

This package does not implement Wave Relay. It defines the safest order for future implementation.

Core product behavior to preserve:

1. Play a single interleaved WAV-family file.
2. Play a multi-mono folder.
3. Support readable sources with any source channel count.
4. Route at most 31 source channels in 1:1 mode.
5. Ignore source channels above 31 in 1:1 mode, with a visible warning.
6. Include all readable source channels, including channels above 31, in mono downmix when safe.
7. Output to any Core Audio device.
8. Treat the Sonic Sphere production target as a 31-channel logical surface: CH001 through CH030 full-range, CH031 LFE.
9. Use Dante Virtual Soundcard or another Dante/Core Audio device as the normal Sonic Sphere production path.
10. Always show the 31-channel source meter.
11. Always show the Mono Monitor Out meter.
12. Keep those meters visible regardless of device, channel count, output mode, DVS state, local monitor state, or mono/1:1 mode.
13. Do not build a dedicated custom SRC engine for the first basic release.
14. Prefer JUCE for SRC when managed SRC is added.
15. Do not block playback solely because sample rates differ if a correct JUCE SRC path exists.
16. Show native-rate, SRC ON, SRC unavailable, and not-bit-perfect status.
17. Provide global volume.
18. Claim bit-perfect only when playback is unmodified.
19. Support read-only sidecar metadata.
20. Support YAML, JSON, and XML sidecars.
21. Use sidecars for metadata, album art paths, and channel mapping.
22. Reference album art by path, never embedded image bytes.
23. Show basic metadata by default with an expandable full metadata tray.
24. Keep future telemetry on a safe non-realtime path.
25. Keep channel walk, local web UI, LFE generation, and CSV validation reports on the roadmap.
26. Keep solo/mute inspection-only and visually separate from production 1:1 playback if added later.

Guiding principle:

> Nothing enters the real-time audio path until it has a reuse decision, an architecture decision, a registry entry, tests, and an audit gate.

## 2. Non-Negotiable Engineering Principles

- Do not improvise audio infrastructure.
- Prefer existing project patterns, then JUCE built-ins, then approved libraries, then study-only references, then custom bounded code only when justified.
- Keep the audio callback thin.
- Keep all callback-reachable code in `Source/rt`.
- Keep UI code out of the audio thread.
- Keep file loading, decoding, folder scanning, metadata parsing, image decoding, report generation, network work, and device reconfiguration outside the audio callback.
- Treat visible meters, Core Audio device visibility, Dante subscriptions, and physical speaker output as separate truths.
- Never claim Sonic Sphere physical proof from local automated tests alone.
- Silence is safer than risky output.
- Every future implementation milestone touching audio must update `docs/rt/audio_surface_registry.md`.
- Update `docs/rt/thread_map.md` whenever thread ownership changes.
- Add an ADR for significant architecture decisions or dependency decisions.
- Stop immediately on failed build, failed guardrail, failed audit, failed callback-safety review, or unclear hardware proof.

Forbidden inside callback-reachable code:

- allocation or freeing
- container resizing
- file I/O or filesystem access
- logging, printing, or string formatting
- JSON, YAML, XML, metadata, filename, or manifest parsing
- UI calls or `MessageManager`
- networking, IPC setup, HTTP, WebSocket, UDP, or shared-memory setup
- Objective-C or Swift runtime calls
- locks, waits, sleeps, futures, joins, or condition variables
- device reconfiguration
- reader/resampler/ring-buffer creation or destruction
- report, waveform, or checksum generation

Permitted inside callback-reachable code only after audit:

- bounded audio buffer reads and writes
- bounded DSP on preallocated state
- bounded gain
- bounded mono sum/downmix math
- bounded peak/clip/non-finite accounting
- simple atomic reads/writes
- preallocated handoff operations
- prepared JUCE audio source processing if audited and accepted

## 3. Source Documents Read

- `task 1 - wave-relay-codex-implementation-work-package-prompt.md`
- `wave-relay-prd-juce-src-roadmap.md`
- `AGENTS.md`
- `docs/rt/realtime_contract.md`
- `docs/rt/thread_map.md`
- `docs/rt/audio_surface_registry.md`
- `docs/rt/realtime-audio-code-library-index.md`
- Shared realtime audio code library index at `/Users/jeremyguillory/Documents/vibecode-projects/All-projects-assets/research reports/realtime-audio-code-library-index.md`
- `docs/rt/codex_workflow.md`
- `docs/rt/adr/template.md`
- `Source/rt/README.md`
- `Source/ui/README.md`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Sonic Sphere FEY 30.1 reference status:

- No separate FEY 30.1 reference file exists in this checkout.
- The PRD defines the production surface as 30 full-range speaker channels plus one LFE channel.
- The shared realtime index includes Sonic Sphere, 30.1, 31-channel, Dante, DVS, and CoreAudio search keys and reinforces that hardware/Dante qualification is a separate manual gate.

## 4. Definitions

- Program surface: fixed 31-channel logical surface.
- Full-range channels: CH001 through CH030.
- LFE channel: CH031 LFE.
- 1:1 mode: source channel N maps to output channel N for channels 1 through 31.
- Ignored source channels: source channels 32 and above in 1:1 mode.
- Mono downmix: single mono monitor signal made from all readable source channels when safe, including channels above 31.
- Bit-perfect: true only when 1:1 mode is active, source/device rates match, SRC is off, master volume is unity, and no audible modification is active.
- SRC ON: sample-rate conversion is active or required; playback is not bit-perfect.
- Local-ready: passes local monitor tests.
- Multichannel-ready: passes local virtual 31-channel tests, such as BlackHole 32/64 if available with at least 31 usable outputs.
- Dante-ready: passes DVS and Dante Controller gates.
- Speaker-proven: passes physical channel-walk or trusted capture proof at the real Sonic Sphere system.

## 5. Threading Model

UI thread owns:

- JUCE components, controls, painting, layout, timers, file choosers, warning banners, metadata display, and meter rendering.

Preparation/background thread owns:

- file I/O, folder scans, deterministic ordering, validation, reader creation, metadata and sidecar parsing, image path resolution, report data, fixture generation, and any future telemetry pump setup.

Decoder/read-ahead thread owns, if added:

- disk reads, decode/read-ahead, refill of approved buffers, optional future prebuffered SRC, and multi-mono alignment.

Audio thread owns:

- the thin callback, real-time kernel, prepared audio pull, 1:1 output mapping, mono bus processing if approved, volume smoothing, silence fill, bounded meter stats, and real-time-safe handoff writes.

Thread map rule:

- Every milestone that adds or changes ownership must update `docs/rt/thread_map.md` in the same task.

## 6. Audio Surface Registry Policy

`docs/rt/audio_surface_registry.md` is the current-state inventory. It is not a changelog.

Every audio-affecting milestone must add or update registry entries for:

- callback paths
- real-time kernel components
- DSP processors
- file playback and transport
- meters
- telemetry handoff
- queues/latest-value slots
- routing and gain
- SRC
- Core Audio/device I/O
- sidecar-to-audio routing influence
- fixtures and guardrails

Every entry must include:

- name
- purpose
- status
- files
- thread ownership
- callback reachability
- reuse decision
- real-time risk
- dependencies
- preparation required outside callback
- tests
- manual verification
- known risks

## 7. Reuse Decision Policy

Before any milestone touches audio, DSP, transport, playback, metering, routing, buffering, thread handoff, telemetry, device I/O, parameters, `Source/rt`, `processBlock`, `getNextAudioBlock`, `prepareToPlay`, or `releaseResources`, write a Reuse Decision.

Required search areas:

1. Existing local project files.
2. JUCE classes, tutorials, modules, and idioms.
3. `docs/rt/realtime-audio-code-library-index.md` and the linked shared index.

Required search terms include, as relevant:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- `Search keys`
- `JUCE`
- `AudioTransportSource`
- `AudioFormatReaderSource`
- `AudioFormatManager`
- `BufferingAudioSource`
- `TimeSliceThread`
- `ProcessorChain`
- `SmoothedValue`
- `BallisticsFilter`
- `AudioProcessorValueTreeState`
- `SliderAttachment`
- `ButtonAttachment`
- `AudioBuffer`
- `AbstractFifo`
- `FloatVectorOperations`
- `Decibels`
- `SPSC`
- `seqlock`
- `lock-free`
- `latest value`
- `VU`
- `PPM`
- `LUFS`
- `R128`
- `BS.1770`
- `true peak`
- `dBTP`
- `SRC`
- `resampler`
- `FFT`
- `spatial`
- `VBAP`
- `DBAP`
- `MBAP`
- `SOFA`
- `HRTF`
- `CoreAudio`
- `Dante`
- `DVS`
- `Sonic Sphere`
- `30.1`

Required Reuse Decision template:

```md
### Reuse Decision Required

Feature:
Existing project pattern to search:
JUCE pattern to search:
Realtime library index terms to search:
Preferred approach:
Rejected approaches:
License/dependency status:
Callback reachability:
Preparation required outside callback:
Operations forbidden in callback:
Tests required:
Audit required before next milestone:
```

Hard ban without explicit approval:

- custom WAV/BWF/RF64/BW64 reader
- custom transport
- custom file decoder
- custom SRC engine
- custom ring buffer
- custom lock-free queue
- custom seqlock/latest-value slot
- custom CoreAudio backend abstraction
- custom plugin parameter system
- custom meter ballistics beyond trivial bounded math
- LUFS or true-peak implementation
- waveform analyzer
- metadata parser if an approved parser exists
- network telemetry transport

## 8. Real-Time Audit Cadence

Run a real-time audit:

1. Before source-code implementation begins.
2. After build/test/guardrail setup.
3. After the first callback or kernel exists.
4. After device enumeration/output selection exists.
5. After test-tone or channel-walk infrastructure exists.
6. After file loading exists, before playback is connected.
7. After playback is connected.
8. After 32-channel and mono meters exist.
9. After mono downmix exists.
10. After metadata/sidecar parsing exists.
11. After volume and bit-perfect indicators exist.
12. Before any release candidate.
13. After every third implementation milestone.
14. After any change touching callback, `Source/rt`, transport, buffers, meters, output routing, device selection, sample-rate behavior, or telemetry.

Audit checklist:

- Trace all audio callback entry points.
- Trace all callback-reachable code.
- Confirm no banned operations are reachable.
- Confirm callback remains thin.
- Confirm allocation happens outside callback.
- Confirm file I/O happens outside callback.
- Confirm metadata parsing happens outside callback.
- Confirm UI work happens outside callback.
- Confirm telemetry publication is bounded and preallocated.
- Confirm meters publish through safe handoff.
- Confirm registry is current.
- Confirm thread map is current.
- Run `scripts/check_rt_audio.sh`.
- Run build and relevant tests.
- Summarize pass/fail and top risks.
- Stop on audit failure.

## 9. Test Fixture Plan

Create deterministic fixtures under a generated fixtures path unless human approval says to commit small binary fixtures.

Minimum fixture set:

1. Silence mono WAV.
2. 1 kHz mono sine.
3. Stereo sine with different amplitudes per channel.
4. 32-channel interleaved WAV with unique frequency or pulse pattern per channel.
5. 33-channel or wider WAV to verify 1:1 ignore and mono inclusion.
6. Multi-mono folder with 32 aligned mono files.
7. Multi-mono folder with mismatched sample counts.
8. Multi-mono folder with mixed bit depths.
9. Multi-mono folder with mixed sample rates.
10. Valid sidecar YAML.
11. Valid sidecar JSON.
12. Valid sidecar XML.
13. Invalid sidecar that warns and does not crash.
14. Sidecar with album art path.
15. Sidecar with missing album art path.
16. bEXT/iXML metadata fixture if feasible.
17. File with no metadata.
18. Sample-rate mismatch fixture.
19. Clip fixture.
20. Non-finite sample fixture for internal float harness if supported.
21. 32-channel channel-walk fixture.

Fixture generator requirements:

- deterministic output
- repeatable names
- documented sample rate, bit depth, channel count, and expected behavior
- no generation in callback or app runtime hot path
- expected failure fixtures included

## 10. Build And Guardrail Infrastructure Plan

Existing scripts:

- `scripts/check_rt_audio.sh`: validates required docs, shared realtime index markers, registry entries, and callback-adjacent banned patterns.
- `scripts/build_debug_macos.sh`: builds the generated macOS Xcode project when one exists; currently fails until `.jucer`/`Builds/MacOSX` is generated.

Future infrastructure must add:

- a test runner script
- a fixture generator script
- Debug and Release build gates
- a local QA checklist
- optional CI only after local scripts are stable

## 11. Figma UI Prototype Branch

Milestone name: Figma UI prototype branch.

This branch must not block backend/audio safety work. It should happen before serious UI implementation.

Future task output:

- Create `docs/ui/figma-prototype-brief.md`.
- Include a copy/paste Figma prompt in that file.
- Do not call Figma from Codex unless a future task explicitly asks for it.

Prototype brief must specify:

- single-window professional utility
- always-visible 32-channel meter
- always-visible mono downmix meter
- file/source information area
- transport controls
- device/output status
- native rate, SRC ON, SRC unavailable, and not-bit-perfect indicators
- global volume control
- validation warning banner
- basic metadata panel
- expandable full metadata tray
- album art placeholder
- channel mapping display
- roadmap placeholders for channel walk, validation report, local web UI, telemetry, and LFE generation
- no per-channel faders in production mode
- inspection-only solo/mute visually separated from production 1:1 mode if ever shown

Suggested copy/paste Figma prompt:

```text
Design a single-window macOS professional audio utility named Wave Relay. It plays WAV-family files and multi-mono folders to Core Audio devices. The interface must feel like a focused production utility, not a marketing page.

Required first-viewport surfaces: a permanent 31-channel source meter labeled CH001-CH030 plus LFE, a permanent Mono Monitor Out meter, source/file information, transport controls, output device and output mode status, source rate/device rate/SRC/not-bit-perfect indicators, global volume, validation warning banner, basic metadata panel, expandable full metadata tray, album art placeholder, and channel mapping summary.

The app must make risk visible: ignored channels above 31, insufficient output device channels, SRC ON, not bit-perfect, DVS detected but not physically proven, and Sonic Sphere physical proof not yet verified.

Do not include per-channel faders in production mode. If solo/mute appears as a future inspection feature, visually isolate it from production 1:1 playback and mark it as not bit-perfect. Include subtle roadmap placeholders for channel walk, CSV validation report, local web UI, telemetry, and LFE generation without making them look available now.
```

## 12. Implementation Roadmap

Each milestone below must be executed as a small future Codex task. Do not combine milestones unless a human explicitly approves it.

### Phase 0: Documentation And Safety Scaffolding Only

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 0, when planning or closing this phase. That guide adds objective documentation and guardrail evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestone 0.1: Locate PRD And Supporting Docs

Purpose: verify the current source documents and prove no implementation is being attempted.

Files likely touched:

- `docs/work-packages/wave-relay-implementation-work-package.md`

### Reuse Decision Required

Feature: documentation discovery only.  
Existing project pattern to search: current docs and scripts.  
JUCE pattern to search: none.  
Realtime library index terms to search: `Decision: use`, `Decision: study`, `CoreAudio`, `Dante`, `Sonic Sphere`, `30.1`.  
Preferred approach: document current state.  
Rejected approaches: source-code implementation.  
License/dependency status: no dependency added.  
Callback reachability: none.  
Preparation required outside callback: all work is outside callback.  
Operations forbidden in callback: not applicable; no callback exists.  
Tests required: guardrail script.  
Audit required before next milestone: documentation-only audit.

Implementation notes:

- Confirm whether a separate Sonic Sphere FEY 30.1 reference exists.
- If missing, cite the PRD and shared index as the current reference sources.

Tests to add: none.

Tests to run:

- `scripts/check_rt_audio.sh`

Manual verification:

- Confirm no C++ source files were added.

Real-time audit requirement:

- Confirm no callback exists.

Stop conditions:

- Missing PRD.
- Missing shared realtime index.

#### Milestone 0.2: Verify Or Update `AGENTS.md`

Purpose: keep repo instructions current before code starts.

Files likely touched:

- `AGENTS.md`

### Reuse Decision Required

Feature: repo instruction guardrails.  
Existing project pattern to search: current `AGENTS.md`.  
JUCE pattern to search: Projucer/JUCE source ownership rules.  
Realtime library index terms to search: `Decision: use`, `Decision: study`, `JUCE`, `CoreAudio`.  
Preferred approach: update instructions only if gaps exist.  
Rejected approaches: product code.  
License/dependency status: no dependency added.  
Callback reachability: none.  
Preparation required outside callback: docs only.  
Operations forbidden in callback: all doc work is outside callback.  
Tests required: guardrail script.  
Audit required before next milestone: verify policy block exists exactly once.

Implementation notes:

- Keep current anti-reinvention block.
- Do not duplicate generated policy blocks.

Tests to add: none.

Tests to run:

- `scripts/check_rt_audio.sh`

Manual verification:

- Confirm there is exactly one realtime policy block.

Real-time audit requirement:

- Documentation audit only.

Stop conditions:

- Conflicting instructions.

#### Milestones 0.3 Through 0.8: Baseline Docs And First Audit

Purpose: keep current docs accurate before implementation.

Files likely touched:

- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`
- `docs/rt/realtime_contract.md`
- `docs/rt/adr/README.md`
- `docs/rt/adr/template.md`
- optional first architecture ADR

### Reuse Decision Required

Feature: documentation and architecture scaffold.  
Existing project pattern to search: existing `docs/rt` files.  
JUCE pattern to search: `AudioAppComponent`, `AudioProcessor`, `getNextAudioBlock`, `processBlock`, `prepareToPlay`, `releaseResources`.  
Realtime library index terms to search: `JUCE`, `CoreAudio`, `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`.  
Preferred approach: update current docs, not source.  
Rejected approaches: implementing callback before project exists.  
License/dependency status: no dependency added.  
Callback reachability: none.  
Preparation required outside callback: all documentation.  
Operations forbidden in callback: no callback exists.  
Tests required: guardrail script.  
Audit required before next milestone: first real-time audio audit.

Implementation notes:

- Create missing docs only if absent.
- Add ADR only for actual architecture decisions, not routine docs edits.

Tests to add: none.

Tests to run:

- `scripts/check_rt_audio.sh`

Manual verification:

- Confirm current state still says no `.jucer`, generated Xcode project, callback, UI, or background worker exists.

Real-time audit requirement:

- Required before Phase 1.

Stop conditions:

- Registry and thread map disagree.

### Phase 1: Build And Guardrail Infrastructure

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 1, when planning or closing this phase. That guide adds objective build, test-runner, fixture-runner, and guardrail evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 1.1 Through 1.7

Purpose: make build/test/guardrail execution boring before product code.

Files likely touched:

- `.jucer` once generated or imported
- `Builds/MacOSX`
- `scripts/build_debug_macos.sh`
- future `scripts/build_release_macos.sh`
- future `scripts/run_tests.sh`
- future `scripts/generate_test_fixtures.sh`
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`
- ADR for JUCE-first architecture if not yet created

### Reuse Decision Required

Feature: JUCE project skeleton and local build/test harness.  
Existing project pattern to search: current scripts and Projucer instructions.  
JUCE pattern to search: Projucer `.jucer`, generated Xcode project, JUCE app skeleton, `AudioAppComponent` vs `AudioProcessor` shape.  
Realtime library index terms to search: `JUCE`, `CoreAudio`, `AudioAppComponent`, `AudioProcessor`, `prepareToPlay`, `getNextAudioBlock`, `processBlock`.  
Preferred approach: use JUCE/Projucer project generation and existing scripts.  
Rejected approaches: hand-editing only Xcode source lists, adding product behavior during scaffolding.  
License/dependency status: confirm JUCE commercial/AGPL status before closed-source distribution.  
Callback reachability: none until callback is created in Phase 2.  
Preparation required outside callback: project generation, scheme discovery, fixture script scaffold.  
Operations forbidden in callback: not applicable yet; scanner must be ready.  
Tests required: Debug build, Release build if feasible, scanner, empty test runner.  
Audit required before next milestone: Phase 1 audit gate.

Implementation notes:

- Use LaunchServices Projucer resave command from `AGENTS.md`; do not run Projucer binary directly if it aborts locally.
- After resave, inspect generated project changes.
- Keep source file additions synchronized with `.jucer`.

Tests to add:

- empty test runner that exits clearly
- fixture generator scaffold with no runtime dependency

Tests to run:

- `scripts/build_debug_macos.sh`
- future Release build script
- `scripts/check_rt_audio.sh`
- future `scripts/run_tests.sh`

Manual verification:

- Confirm exactly one Xcode project/workspace and one intended scheme.

Real-time audit requirement:

- Required after build/guardrail infrastructure.

Stop conditions:

- Projucer fails.
- Multiple schemes without explicit selection.
- Build cannot identify a target.
- Guardrail fails.

### Phase 2: Minimal Audio Kernel With Silence Only

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 2, when planning or closing this phase. That guide adds objective silence-output, callback-stress, timing, allocation, and blocking evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 2.1 Through 2.5

Purpose: create the first callback boundary and output silence only.

Files likely touched:

- `.jucer`
- `Source/rt/AudioKernel.*`
- callback host source
- tests
- registry and thread map

### Reuse Decision Required

Feature: thin callback and silence kernel.  
Existing project pattern to search: no local callback exists; search future generated JUCE skeleton.  
JUCE pattern to search: `prepareToPlay`, `getNextAudioBlock`, `releaseResources`, `processBlock`, `AudioBuffer`, `dsp::AudioBlock`.  
Realtime library index terms to search: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio render callback constraints`.  
Preferred approach: JUCE callback lifecycle delegates to `Source/rt` silence kernel.  
Rejected approaches: file playback, meters, device routing, logging, allocation, or UI from callback.  
License/dependency status: JUCE only; no new external dependency.  
Callback reachability: yes, silence kernel only.  
Preparation required outside callback: allocate/prep all kernel state before audio starts.  
Operations forbidden in callback: allocation, locks, I/O, logging, UI, parsing, device changes.  
Tests required: stress over block sizes and sample rates, scanner, build.  
Audit required before next milestone: callback audit.

Implementation notes:

- Callback should fill outputs with silence and return.
- No file loading, transport, or meters.

Tests to add:

- block sizes 16, 32, 64, 128, 256, 512, 1024, 2048
- sample rates 44.1, 48, 96 if harness supports

Tests to run:

- Debug build
- guardrail scanner
- audio callback stress harness

Manual verification:

- app launches and remains silent

Real-time audit requirement:

- Required after callback exists.

Stop conditions:

- Any banned callback pattern appears.
- Callback does more than silence delegation.

### Phase 3: Device Enumeration And Output Status

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 3, when planning or closing this phase. That guide adds objective device-fact, channel-count, proof-lane, and callback-boundary evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 3.1 Through 3.6

Purpose: show Core Audio device facts without touching callback from UI.

Files likely touched:

- UI device model
- background/device service
- `Source/ui`
- registry and thread map

### Reuse Decision Required

Feature: Core Audio device enumeration and status.  
Existing project pattern to search: current generated JUCE device manager usage.  
JUCE pattern to search: `AudioDeviceManager`, device selector components, Core Audio device types.  
Realtime library index terms to search: `CoreAudio`, `CoreAudio Device Enumeration`, `Dante Virtual Soundcard`, `DVS`, `CoreAudio multichannel format negotiation`, `BlackHole`.  
Preferred approach: JUCE device manager first, direct CoreAudio stream configuration check only if JUCE is insufficient for true 30/31/32-channel counts.  
Rejected approaches: custom CoreAudio backend abstraction, device reconfiguration inside callback.  
License/dependency status: JUCE and Apple APIs only; DVS is runtime commercial dependency, not vendored code.  
Callback reachability: device facts must not be fetched from callback.  
Preparation required outside callback: enumerate, refresh, select, and validate device on UI/background side.  
Operations forbidden in callback: CoreAudio device queries, reconfiguration, logging, UI state mutation.  
Tests required: built-in output, external device if present, BlackHole if installed, DVS if installed.  
Audit required before next milestone: device audit.

Implementation notes:

- DVS name detection is only a hint, not proof.
- Device output channel count must use reliable stream configuration for high channel counts.

Tests to add:

- device list model tests
- channel-count display tests
- insufficient-channel status tests

Tests to run:

- build
- guardrail scanner
- device enumeration tests

Manual verification:

- built-in output detected
- any external/Core Audio device detected
- BlackHole 32/64 and DVS checked only if installed

Real-time audit requirement:

- Required after device selection exists.

Stop conditions:

- Device refresh can block callback.
- Device output count is inferred only from layout name.

### Phase 4: Internal Test Signal And Channel-Walk Foundation

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 4, when planning or closing this phase. That guide adds objective channel-walk identity, inactive-channel silence, level, and callback-safety evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 4.1 Through 4.5

Purpose: add deterministic test signals for routing proof, not production features.

Files likely touched:

- `Source/rt`
- tests
- registry and thread map

### Reuse Decision Required

Feature: bounded internal test tone and 32-channel channel walk.  
Existing project pattern to search: existing kernel/test harness.  
JUCE pattern to search: `dsp::Oscillator`, `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`.  
Realtime library index terms to search: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Sonic Sphere`, `30.1`, `Dante`.  
Preferred approach: simple bounded preallocated generator or JUCE oscillator if callback-safe after audit.  
Rejected approaches: arbitrary synthesizer, file-backed test source, logging from callback.  
License/dependency status: JUCE only; no external dependency.  
Callback reachability: yes, if generator runs in callback.  
Preparation required outside callback: precompute frequencies, state, and channel schedule.  
Operations forbidden in callback: allocation, vector resize, file I/O, formatting, UI calls.  
Tests required: exactly one active channel at a time, silence elsewhere, scanner.  
Audit required before next milestone: test signal audit.

Implementation notes:

- Gate as development/test infrastructure.
- Route through the same program bus future playback will use.

Tests to add:

- CH001 through CH032 activation sequence
- silence on inactive outputs
- mono meter expectation if meter exists later

Tests to run:

- build
- scanner
- channel-walk unit/stress tests
- optional BlackHole capture

Manual verification:

- audible/captured channel walk only when suitable device exists

Real-time audit requirement:

- Required after channel-walk infrastructure.

Stop conditions:

- Generator allocates in processing.
- Active channel identity is ambiguous.

### Phase 5: Fixture Generation

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 5, when planning or closing this phase. That guide adds objective fixture-manifest, deterministic-generation, per-channel-stat, and expected-failure evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 5.1 Through 5.6

Purpose: create deterministic test assets outside runtime paths.

Files likely touched:

- fixture generator script
- tests
- docs
- registry entry for fixtures

### Reuse Decision Required

Feature: deterministic WAV and sidecar fixture generation.  
Existing project pattern to search: scripts folder.  
JUCE pattern to search: JUCE audio writer only if using C++; otherwise use standard scripting outside app runtime.  
Realtime library index terms to search: `AudioBuffer`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`.  
Preferred approach: generated fixtures outside app runtime; no product dependency.  
Rejected approaches: embedding large binaries without approval, generating fixtures from callback, custom product decoder.  
License/dependency status: document generator tool licenses; no runtime dependency unless approved.  
Callback reachability: none.  
Preparation required outside callback: all fixture generation.  
Operations forbidden in callback: all fixture work.  
Tests required: deterministic rerun, metadata validation, expected failures.  
Audit required before next milestone: fixture path audit.

Implementation notes:

- Prefer small generated fixtures and stable output.
- Store large generated files outside Git or under ignored path.

Tests to add:

- fixture manifest verification
- hash/stability check if practical

Tests to run:

- generator
- scanner
- build if product project exists

Manual verification:

- inspect fixture manifest and expected behavior table

Real-time audit requirement:

- Required only to confirm no runtime/callback path changed.

Stop conditions:

- Generator output is nondeterministic without explanation.
- Fixture files are too large for repo without approval.

### Phase 6: Source Loading And Validation, No Playback Yet

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 6, when planning or closing this phase. That guide adds objective source-validation, negative-fixture, metadata-discovery, and callback-reachability evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 6.1 Through 6.8

Purpose: validate sources off the audio thread before connecting playback.

Files likely touched:

- source loader/validator
- `Source/ui` or background model
- tests
- registry and thread map

### Reuse Decision Required

Feature: single WAV-family and multi-mono source validation.  
Existing project pattern to search: none yet; generated project services.  
JUCE pattern to search: `AudioFormatManager`, `AudioFormatReader`, `WavAudioFormat`, metadata APIs.  
Realtime library index terms to search: `JUCE`, `AudioFormatManager`, `AudioFormatReader`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`, `CoreAudio`.  
Preferred approach: JUCE readers first; no playback connection yet.  
Rejected approaches: custom WAV parser, libsndfile in basic release unless JUCE fails required cases, file I/O in callback.  
License/dependency status: JUCE license applies; no libsndfile unless ADR and approval.  
Callback reachability: none.  
Preparation required outside callback: file open, folder scan, reader creation, validation, metadata discovery.  
Operations forbidden in callback: all file, reader, metadata, and directory work.  
Tests required: valid/invalid single and multi-mono fixtures.  
Audit required before next milestone: file-loading audit before playback connection.

Implementation notes:

- Deterministic multi-mono ordering.
- Reject ambiguous ordering or require confirmation.
- Reject mixed bit depths and mismatched sample counts for 1:1.
- Mixed sample rates follow PRD behavior.

Tests to add:

- valid mono/stereo/32/33-channel load
- valid 32-file multi-mono folder
- mismatched sample count fails
- mixed bit depth fails
- invalid file fails gracefully

Tests to run:

- build
- scanner
- source validation tests

Manual verification:

- load examples through UI only if UI exists

Real-time audit requirement:

- Required before playback is connected.

Stop conditions:

- Reader creation reaches callback.
- Source validation blocks UI without progress/cancel plan.

### Phase 7: Playback Preparation And Buffer Architecture

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 7, when planning or closing this phase. That guide adds objective prepared-state, seek/reset, underrun-to-silence, ownership, and architecture-boundary evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 7.1 Through 7.6

Purpose: decide prepared playback architecture before user-file playback.

Files likely touched:

- playback preparation layer
- registry and thread map
- ADR

### Reuse Decision Required

Feature: prepared playback and buffer/transport strategy.  
Existing project pattern to search: current source loader and callback kernel.  
JUCE pattern to search: `AudioTransportSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, `TimeSliceThread`, `AbstractFifo`, `AudioBuffer`.  
Realtime library index terms to search: `AudioTransportSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, `TimeSliceThread`, `SPSC`, `lock-free`, `AbstractFifo`, `CHOC SPSC FIFO`.  
Preferred approach: JUCE transport/source/buffering pattern first.  
Rejected approaches: custom transport, custom ring buffer, custom lock-free queue unless explicitly approved.  
License/dependency status: JUCE license; CHOC ISC only if approved and needed.  
Callback reachability: prepared source pull may be callback-reachable after audit.  
Preparation required outside callback: reader creation, buffering setup, seek/reset preparation, source snapshots.  
Operations forbidden in callback: file open, reader creation/destruction, queue allocation, lock, logging.  
Tests required: prepared state ownership, seek/reset safety, scanner.  
Audit required before next milestone: architecture audit.

Implementation notes:

- Define 32-channel program bus and mono bus explicitly.
- Do not play user files yet unless tests prove safety.

Tests to add:

- prepared source state lifecycle
- seek/reset outside callback
- underrun-to-silence behavior

Tests to run:

- build
- scanner
- preparation tests

Manual verification:

- inspect registry and ADR

Real-time audit requirement:

- Required because transport architecture is hard to reverse.

Stop conditions:

- Custom buffer/queue proposed without approval.
- Ownership is unclear.

Execution note, 2026-06-14:

- Completed Phase 7 as playback-preparation architecture only.
- Added tested value-state preparation in `Source/ui/PlaybackPreparation.*`.
- Chose future JUCE `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`.
- Did not add custom transport, ring buffer, lock-free queue, callback reader pull, or audible playback.
- Documented the decision in `docs/rt/adr/0007-juce-playback-preparation-architecture.md`.
- Updated `docs/rt/audio_surface_registry.md`, `docs/rt/thread_map.md`, and `docs/rt/first_setup_verification.md`.
- Verified with tests, fixture verify, realtime guardrail, callback audits, Debug build, and Release build.

### Phase 8: 1:1 Playback For First 32 Channels

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 8, when planning or closing this phase. That guide adds objective 32-channel identity, 33-channel ignore, unused-output silence, insufficient-device block, and optional virtual-device capture evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 8.1 Through 8.6

Purpose: connect validated source to 1:1 playback.

Files likely touched:

- playback engine
- `Source/rt`
- tests
- UI status
- registry and thread map

### Reuse Decision Required

Feature: 1:1 playback for channels 1 through 32.  
Existing project pattern to search: prepared playback architecture from Phase 7.  
JUCE pattern to search: `AudioSource`, `AudioBuffer`, `AudioFormatReaderSource`, `BufferingAudioSource`, `FloatVectorOperations`.  
Realtime library index terms to search: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Dante`, `BlackHole`, `Sonic Sphere`, `30.1`.  
Preferred approach: prepared JUCE source path and bounded channel copy/map.  
Rejected approaches: hidden remap, hidden gain, custom decoder, file I/O in callback.  
License/dependency status: JUCE only unless ADR says otherwise.  
Callback reachability: yes.  
Preparation required outside callback: validated source, prepared reader/source, output mode state.  
Operations forbidden in callback: source validation, reader construction, warnings formatting, UI calls.  
Tests required: 32-channel and 33-channel routing, silence unused outputs, stress.  
Audit required before next milestone: playback audit.

Implementation notes:

- Output channels above active program are silent.
- Devices with fewer outputs than active width block 1:1 before playback.

Tests to add:

- 32-channel fixture maps 1:1
- 33-channel fixture ignores above 32 in 1:1
- channels above 32 do not affect 1:1 output
- start/stop/seek stress

Tests to run:

- build
- scanner
- playback tests
- optional BlackHole capture

Manual verification:

- capture 32-channel output only when a suitable virtual/device path exists

Real-time audit requirement:

- Required after playback connection.

Stop conditions:

- Meter movement treated as physical proof.
- Playback runs when device output count is insufficient.

Execution note, 2026-06-14:

- Completed Phase 8 as a bounded prepared-source 1:1 router.
- Added `Source/rt/PlaybackEngine.*` and callback delegation from `WaveRelayAudioComponent::getNextAudioBlock`.
- Added tests for 32-channel mapping, 33-channel ignore behavior, insufficient-output blocking, start/stop/seek behavior, and oversized-block silence.
- Did not add UI file loading, file-backed user playback, custom decoder, hidden remap, hidden gain, or physical Sonic Sphere proof.
- Left `AudioFormatReaderSource`, `BufferingAudioSource`, and `AudioTransportSource` unapproved for user-file callback playback until a later source-handoff audit resolves file I/O, locks, and underrun behavior.
- Documented the decision in `docs/rt/adr/0008-bounded-one-to-one-playback-router.md`.
- Updated `docs/rt/audio_surface_registry.md`, `docs/rt/thread_map.md`, and `docs/rt/first_setup_verification.md`.

### Phase 9: Always-Visible Meters

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 9, when planning or closing this phase. That guide adds objective meter-correctness, mono-meter above-32 contribution, clip/non-finite, UI polling, and meter-proof-boundary evidence expectations; it supplements the tests below and does not replace any existing tests or audits.
- Project note: meter accuracy needs a data-driven verification pass. Use deterministic golden fixtures with known per-channel RMS, peak, clip count, non-finite count, and silence/activity expectations, then compare `MeterHandoff` snapshots and UI display-model output against those expected values with explicit numeric tolerances. This proves the meters are reporting source truth accurately; it still does not prove Dante routing or physical speaker output.

#### Milestones 9.1 Through 9.8

Purpose: add 32-channel program meter and mono downmix meter.

Files likely touched:

- `Source/rt`
- meter handoff
- UI meter view
- tests
- registry and thread map

### Reuse Decision Required

Feature: 32-channel meter and mono downmix meter.  
Existing project pattern to search: current kernel and any test signal meter points.  
JUCE pattern to search: `AudioBuffer`, `FloatVectorOperations`, `Decibels`, `dsp::BallisticsFilter`.  
Realtime library index terms to search: `VU`, `PPM`, `LUFS`, `R128`, `BS.1770`, `true peak`, `dBTP`, `BallisticsFilter`, `SPSC`, `seqlock`, `latest value`, `CHOC SPSC FIFO`.  
Preferred approach: peak and clip indicators first through bounded atomics/latest-value handoff.  
Rejected approaches: LUFS/true peak, custom ballistics, network telemetry, UI drawing from callback.  
License/dependency status: JUCE or trivial bounded math only; CHOC ISC only if approved.  
Callback reachability: bounded meter stats yes; UI rendering no.  
Preparation required outside callback: allocate meter arrays and handoff storage before playback.  
Operations forbidden in callback: allocation, UI calls, formatting, networking, IPC setup.  
Tests required: channel walk, mono activity, clip/silence, UI polling.  
Audit required before next milestone: meter audit.

Implementation notes:

- Both meters always visible regardless of output mode/device.
- Mono meter includes readable source channels above 32.

Tests to add:

- CH001-CH032 meter correctness
- golden-fixture RMS/peak accuracy with explicit tolerance thresholds
- mono meter includes above-32 source contribution
- clip fixture triggers clip
- silence shows silence

Tests to run:

- build
- scanner
- meter tests
- 10-minute stress if feasible

Manual verification:

- UI meters update at display cadence, never from callback

Real-time audit requirement:

- Required after meters exist.

Stop conditions:

- Meter publication allocates or locks.
- UI calls are callback reachable.

Execution note, 2026-06-14:

- Added `MeterHandoff` fixed latest-value atomics for 32-channel program peaks, mono downmix peak, clip counts, non-finite counts, and sequence.
- `PlaybackEngine` publishes silence meter state for blocked/stopped paths and latest stats after successful 1:1 routing.
- Mono meter scans readable prepared-source scratch channels, so source channels above CH032 can affect mono monitoring without routing to program output.
- Added always-visible UI meter text through `MeterDisplayModel` and message-thread timer polling.
- Added `MeterHandoffTest` and `MeterDisplayModelTest`.
- Added ADR 0009 and updated `AUD-005` plus thread ownership docs.

### Phase 10: Mono Downmix Playback Mode

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 10, when planning or closing this phase. That guide adds objective mono/stereo/32/33-plus downmix, output-channel silence, not-bit-perfect, and callback-safety evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 10.1 Through 10.5

Purpose: add mono monitor playback from all readable source channels.

Files likely touched:

- `Source/rt`
- playback mode state
- UI status
- tests
- registry and thread map

### Reuse Decision Required

Feature: mono downmix playback.  
Existing project pattern to search: meter mono path and playback engine.  
JUCE pattern to search: `AudioBuffer`, `FloatVectorOperations`, `SmoothedValue`.  
Realtime library index terms to search: `AudioBuffer`, `FloatVectorOperations`, `Decibels`, `SRC`, `CoreAudio`.  
Preferred approach: bounded deterministic mono sum over prepared source channels.  
Rejected approaches: stereo downmix, hidden normalization, hidden bass management.  
License/dependency status: JUCE/trivial bounded math only.  
Callback reachability: yes, if downmix runs in callback.  
Preparation required outside callback: source channel count, gain policy, buffers, mode state.  
Operations forbidden in callback: allocation, warning formatting, source validation, file reads.  
Tests required: mono/stereo/32/33-plus downmix correctness.  
Audit required before next milestone: downmix audit.

Implementation notes:

- Mono downmix is not bit-perfect.
- Output mono to device output channel 1 by default.

Tests to add:

- mono source downmix
- stereo amplitude fixture expected result
- 32-channel fixture expected result
- 33-plus includes above-32 channels

Tests to run:

- build
- scanner
- downmix tests

Manual verification:

- built-in output/headphones in mono mode

Real-time audit requirement:

- Required after mono downmix exists.

Stop conditions:

- Downmix omits above-32 channels without explicit reason.
- Stereo downmix appears.

Execution note, 2026-06-14:

- Added `PlaybackOutputMode` with default 1:1 and outside-callback mono monitor configuration.
- Mono monitor mode sums all finite readable prepared-source scratch channels, including channels above CH032, into output channel 1 only.
- Output channels above channel 1 stay silent in mono monitor mode; no stereo downmix, hidden normalization, bass management, SRC, or volume smoothing was added.
- Added `PlaybackEngineMonoDownmixTest` for mono, stereo, 32-channel, and 33-channel sources.
- Updated UI status text, ADR 0010, `AUD-012`, thread map, and audit notes.

### Phase 11: Global Volume And Bit-Perfect/SRC Indicators

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 11, when planning or closing this phase. That guide adds objective bit-perfect truth-table, gain-smoothing, SRC-status, post-gain-meter, and callback-safety evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 11.1 Through 11.8

Purpose: add master volume, smoothing, and truthful playback status.

Files likely touched:

- `Source/rt`
- UI controls/status
- tests
- registry and thread map

### Reuse Decision Required

Feature: volume smoothing and bit-perfect/SRC status.  
Existing project pattern to search: current parameter handoff and playback state.  
JUCE pattern to search: `SmoothedValue`, `AudioProcessorValueTreeState`, `SliderAttachment`, `ButtonAttachment`, `Decibels`, `applyGainRamp`.  
Realtime library index terms to search: `SmoothedValue`, `Decibels`, `SRC`, `resampler`, `r8brain`, `libsamplerate`, `SpeexDSP`.  
Preferred approach: JUCE smoothing and status model; no dedicated SRC engine in basic release.  
Rejected approaches: custom smoothing system, custom SRC, hidden conversion, blocking mismatch solely when JUCE path is correct.  
License/dependency status: JUCE only; external SRC requires future ADR and approval.  
Callback reachability: smoothed scalar gain yes; status computation no.  
Preparation required outside callback: parameter handoff, status decision, SRC path preparation if any.  
Operations forbidden in callback: UI reads, status string formatting, SRC creation/reconfiguration.  
Tests required: unity/non-unity bit-perfect, mono not-bit-perfect, SRC ON status.  
Audit required before next milestone: status/volume audit.

Implementation notes:

- Claim bit-perfect only for unmodified 1:1 native-rate unity playback.
- Source/device mismatch shows SRC/not-bit-perfect if playable.

Tests to add:

- unity volume bit-perfect conditions
- non-unity volume not-bit-perfect
- mono downmix not-bit-perfect
- mismatch rate status
- no custom SRC added

Tests to run:

- build
- scanner
- status tests

Manual verification:

- UI badges update clearly before and during playback

Real-time audit requirement:

- Required after volume/status exists.

Stop conditions:

- Bit-perfect status can lie.
- Any custom SRC appears.

Execution note, 2026-06-14:

- Added JUCE `SmoothedValue` master-gain smoothing in `PlaybackEngine`.
- Added atomic outside-callback master-gain target handoff and a UI master-volume slider.
- Added `PlaybackStatusModel` for UI-side bit-perfect/SRC/status truth.
- Bit-perfect is true only for prepared, 1:1, native-rate, unity-volume playback with no active SRC.
- Mono monitor mode, non-unity volume, SRC ON, and SRC unavailable mismatch are not bit-perfect.
- Added `PlaybackEngineVolumeTest` and `PlaybackStatusModelTest`.
- Added ADR 0011 and `AUD-013`.

### Phase 12: Basic Metadata And Sidecar Read-Only Support

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 12, when planning or closing this phase. That guide adds objective sidecar-parse, invalid-sidecar, unknown-field, album-art-placeholder, routing-non-mutation, and callback-boundary evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 12.1 Through 12.9

Purpose: show useful metadata without making playback fragile.

Files likely touched:

- metadata/sidecar loader
- UI metadata panel
- tests
- registry and thread map
- ADR if adding parser dependency

### Reuse Decision Required

Feature: read-only metadata and YAML/JSON/XML sidecars.  
Existing project pattern to search: source loader and sidecar discovery plan.  
JUCE pattern to search: JUCE metadata support, `var`, `JSON`, XML utilities if available.  
Realtime library index terms to search: `JSON`, `XML`, `YAML`, `metadata`, `libsndfile`, `bEXT`, `iXML`.  
Preferred approach: parse sidecars off callback with approved libraries; JSON/XML through available JUCE or approved parser; YAML only after dependency review.  
Rejected approaches: callback parsing, strict generic playback blocking, embedded base64 artwork.  
License/dependency status: every parser dependency needs license review; no dependency in callback.  
Callback reachability: none.  
Preparation required outside callback: sidecar discovery, parse, album art path resolution, display model.  
Operations forbidden in callback: all parsing, image decode, path checks, metadata lookup.  
Tests required: YAML/JSON/XML valid and invalid fixtures, album art placeholder, missing sidecar.  
Audit required before next milestone: metadata audit.

Implementation notes:

- Sidecars are read-only.
- Unknown fields are tolerated.
- Channel mapping labels display, but do not silently alter 1:1 output.

Tests to add:

- valid sidecars
- invalid sidecar warns
- missing album art placeholder
- channel mapping display

Tests to run:

- build
- scanner
- sidecar tests

Manual verification:

- metadata tray displays basic and expanded views

Real-time audit requirement:

- Required after sidecar parsing exists.

Stop conditions:

- Parser dependency license is unclear.
- Sidecar changes production routing silently.

Execution note, 2026-06-14:

- Added `MetadataSidecar` for UI-side JSON/XML/YAML sidecar parsing and display-only metadata summaries.
- JSON uses JUCE `JSON`; XML uses JUCE `XmlDocument`; YAML is limited to flat read-only `key: value` display fields.
- No external parser dependency was added.
- Album art remains a path reference; missing art displays a placeholder warning and no image decode is attempted.
- Unknown fields are tolerated and counted.
- Channel labels display but do not write into `PlaybackPreparation` or `PlaybackEngine`.
- Added a visible metadata status area to the app; no source-selection workflow exists yet.
- Added `MetadataSidecarTest` for valid JSON/XML/YAML, invalid JSON warning, unknown-field tolerance, missing sidecar, missing album-art placeholder, channel-label display, and 1:1 routing non-mutation.
- Added ADR 0012 and `AUD-014`.

### Phase 13: UI Composition And Figma-Informed Layout

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 13, when planning or closing this phase. That guide adds objective UI-state, smoke-launch, always-visible-meter, warning-state, timer-polling, and UI/audio-boundary evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 13.1 Through 13.7

Purpose: build a usable single-window utility after safety surfaces exist.

Files likely touched:

- `docs/ui/figma-prototype-brief.md`
- UI components
- tests
- registry only if audio-facing UI state changes

### Reuse Decision Required

Feature: production utility UI composition.  
Existing project pattern to search: current UI components and Figma brief.  
JUCE pattern to search: `Component`, `Timer`, device selector, `SliderAttachment` if plugin-style parameters exist.  
Realtime library index terms to search: `meter`, `VU`, `PPM`, `Dante`, `DVS`, `CoreAudio`.  
Preferred approach: JUCE UI reads prepared non-realtime state and timer-polled meter snapshots.  
Rejected approaches: UI polling callback-owned objects directly, page/marketing layout, production faders.  
License/dependency status: JUCE only unless UI dependency approved.  
Callback reachability: none from UI.  
Preparation required outside callback: display models and snapshots.  
Operations forbidden in callback: all UI calls.  
Tests required: UI smoke, meters always visible, warning states.  
Audit required before next milestone: UI/audio boundary audit.

Implementation notes:

- Always show both meters.
- Do not hide risk states.
- No per-channel faders in production mode.

Tests to add:

- UI state snapshot tests if practical
- smoke launch
- warning banner states

Tests to run:

- build
- scanner
- UI smoke

Manual verification:

- single-window layout at minimum expected size
- text fits and does not overlap

Real-time audit requirement:

- Required for UI/audio boundary.

Stop conditions:

- UI can call callback-owned state unsafely.
- Meters become optional/hidden.

Completed Phase 13 implementation note:

- Added a Figma prototype brief for the current one-window utility shell.
- Reworked the JUCE app surface into Output Device, Playback Truth, Source Metadata, Warnings, and Meters panels.
- Kept the 32-channel program meter and mono downmix meter in the primary window.
- Added model-visible warning strings for insufficient outputs, missing hardware proof, no prepared source, and SRC/not-bit-perfect states.
- Added a model-owned 20 Hz meter display polling contract.
- Updated tests for warning visibility, always-visible meter text, and timer polling cadence.
- Updated `AUD-015` and the thread map for the UI/audio boundary.

### Phase 14: Validation Report And CSV-First Diagnostics

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 14, when planning or closing this phase. That guide adds objective CSV schema, escaping, snapshot-source, proof-lane, and callback-boundary evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 14.1 Through 14.5

Purpose: make source/device/status truth exportable without touching audio path.

Files likely touched:

- report model/exporter
- UI command
- tests
- registry if report reads audio-facing state

### Reuse Decision Required

Feature: CSV validation report export.  
Existing project pattern to search: source validation and status model.  
JUCE pattern to search: file save dialog and text output outside callback.  
Realtime library index terms to search: `metadata`, `Dante`, `CoreAudio`, `CSV`.  
Preferred approach: snapshot current non-realtime validation state and write CSV from UI/background path.  
Rejected approaches: PDF report in basic release, report generation in callback.  
License/dependency status: no new dependency.  
Callback reachability: none.  
Preparation required outside callback: validation snapshot.  
Operations forbidden in callback: report generation, string formatting, file writing.  
Tests required: CSV fields and escaping, no callback reachability.  
Audit required before next milestone: report path audit.

Implementation notes:

- Include source path, source type, channel counts, ignored channels, mono inclusion, sample rate, bit depth, duration, sidecar, device, SRC, bit-perfect, and warnings.

Tests to add:

- CSV content fixture tests

Tests to run:

- build
- scanner
- report tests

Manual verification:

- export small report and inspect content

Real-time audit requirement:

- Confirm no report work is callback reachable.

Stop conditions:

- Report data requires callback synchronization that can block.

Completed Phase 14 implementation note:

- Added `ValidationReport` as a UI-side/non-realtime snapshot-to-CSV model.
- Added stable v1 CSV headers, quote escaping, proof-lane labels, source/device/playback/metadata fields, and hardware-proof warnings.
- Added `ValidationReportTest` for schema stability, escaping, required fields, proof lanes, and no `Speaker-proven` claim.
- Added `docs/testing/validation-report-schema.md` and `docs/testing/validation-report-sample.csv`.
- Added a `Copy CSV report` UI command that copies the current non-realtime snapshot to the clipboard.
- Updated `AUD-016`, `thread_map.md`, and `Source/ui/README.md`.
- Did not add file-save UI in the callback-host component; file-save export remains deferred to a future non-callback-adjacent UI component.

### Phase 15: Local Multichannel Qualification

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 15, when planning or closing this phase. That guide adds objective local-monitor, BlackHole/virtual-device capture, channel-identity, inactive-channel silence, and proof-lane evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 15.1 Through 15.7

Purpose: prove local behavior before Dante/Sonic Sphere claims.

Files likely touched:

- test scripts
- docs/checklists
- optional capture harness

### Reuse Decision Required

Feature: local multichannel test gate.  
Existing project pattern to search: test harness, fixture generator, BlackHole availability.  
JUCE pattern to search: Core Audio device selection and output channel validation.  
Realtime library index terms to search: `BlackHole`, `CoreAudio`, `Dante`, `DVS`, `Sonic Sphere`, `30.1`.  
Preferred approach: local Core Audio tests plus optional BlackHole 32/64 capture.  
Rejected approaches: claiming physical proof from meters or virtual devices.  
License/dependency status: BlackHole runtime optional; no vendored dependency.  
Callback reachability: no new behavior unless capture hook is added, which needs its own decision.  
Preparation required outside callback: device setup and capture scripts.  
Operations forbidden in callback: test logging, capture file I/O, route discovery.  
Tests required: built-in, stereo, BlackHole if available, 32-channel fixture.  
Audit required before next milestone: local qualification audit.

Implementation notes:

- Label results Local-ready or Multichannel-ready only.
- Do not label Dante-ready without DVS/Dante Controller gates.

Tests to add:

- local monitor test checklist
- BlackHole capture check if installed

Tests to run:

- build
- scanner
- local qualification scripts

Manual verification:

- built-in output mono downmix
- BlackHole 32/64 capture if installed

Real-time audit requirement:

- Required before release candidate work.

Stop conditions:

- Results overstate hardware proof.

Completed Phase 15 implementation note:

- Added `scripts/run_local_qualification.sh` to run the full headless/unit suite, fixture verification, realtime guardrail, and Core Audio device snapshot capture outside the app process.
- Added `docs/testing/local-multichannel-qualification.md` to define the runner artifacts, proof lanes, label rules, manual checklist, and CSV schema.
- The runner records exact BlackHole/DVS availability notes and keeps `Local-ready`, `Multichannel-ready`, Dante routing, and speaker proof as `not claimed` unless the required external evidence is attached.
- No callback behavior, capture engine, CoreAudio backend abstraction, Dante integration, or physical Sonic Sphere proof claim was added.

### Phase 16: Manual Dante/Sonic Sphere Production Gate

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 16, when planning or closing this phase. That guide adds objective automated preflight, Dante route-export, channel-walk, soak, and physical/capture proof-lane evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 16.1 Through 16.8

Purpose: separate local app readiness from Dante/Sonic Sphere production proof.

Files likely touched:

- manual runbook
- test result template
- optional docs only

### Reuse Decision Required

Feature: manual Dante/Sonic Sphere production gate.  
Existing project pattern to search: local qualification docs and PRD gate.  
JUCE pattern to search: none beyond device visibility already implemented.  
Realtime library index terms to search: `Dante Virtual Soundcard`, `DVS`, `Dante Controller`, `CoreAudio`, `Sonic Sphere`, `30.1`, `BlackHole`.  
Preferred approach: manual runbook with explicit evidence boundaries.  
Rejected approaches: automated local proof of physical speaker output.  
License/dependency status: DVS and Dante Controller are commercial/runtime tools, not vendored code.  
Callback reachability: none.  
Preparation required outside callback: network/device/controller setup.  
Operations forbidden in callback: all production evidence capture and route export.  
Tests required: DVS visibility, Dante Controller routing, channel walk, physical/capture proof, soak.  
Audit required before release: production gate audit.

Manual gate requirements:

1. Wired gigabit Dante network.
2. DVS or Dante/Core Audio device running and visible.
3. Device exposes at least 32 output channels.
4. Dante Controller shows expected sample rate and clock domain.
5. Dante subscriptions/routes are configured and exported.
6. Wave Relay sees the device with correct output channel count.
7. 32-channel channel walk is played.
8. Each Dante transmit channel is confirmed.
9. Physical speaker or trusted capture verification confirms channel identity.
10. Meters, CoreAudio visibility, and Dante route state are not treated as physical proof by themselves.
11. Soak test runs at least 30 minutes at intended production buffer size.

Tests to add:

- manual evidence checklist
- production result template

Tests to run:

- local build and scanner before manual session
- manual DVS/Dante/Sonic Sphere checklist

Manual verification:

- required; cannot be replaced by automation

Real-time audit requirement:

- Required before any Speaker-proven claim.

Stop conditions:

- Wi-Fi Dante path.
- clock warnings.
- missing subscriptions.
- channel identity mismatch.
- physical/capture proof unavailable.

Completed Phase 16 implementation note:

- Added `scripts/run_production_preflight.sh` to build a production preflight packet from local qualification, Debug build, Release build, guardrails, fixture verification, and Core Audio device snapshotting.
- Added `docs/testing/dante-sonic-sphere-production-gate.md` to define `Dante-ready` and `Speaker-proven` evidence requirements, stop conditions, and label rules.
- The preflight generates a production result template for Dante Controller route export, channel-walk proof, physical/capture evidence, and 30-minute soak results.
- The preflight explicitly keeps `Dante-ready`, `Dante-routed`, and `Speaker-proven` as `not claimed`.
- No callback behavior, Dante automation, capture engine, route export automation, network inspection, or physical Sonic Sphere proof inference was added.

### Phase 17: Release Candidate Hardening

Objective test-plan note:

- Also call `docs/testing/wave-relay-objective-audio-test-gate-plan.md`, Gate 17, when planning or closing this phase. That guide adds objective full-suite, fixture, guardrail, callback timing, allocation/blocking, soak, memory-growth, device, and release-label evidence expectations; it supplements the tests below and does not replace any existing tests or audits.

#### Milestones 17.1 Through 17.8

Purpose: stabilize the basic release without adding new product features.

Files likely touched:

- bug fixes only
- release checklist
- docs

### Reuse Decision Required

Feature: release candidate hardening.  
Existing project pattern to search: all implemented audio surfaces and registry entries.  
JUCE pattern to search: any callback/device/transport APIs touched by fixes.  
Realtime library index terms to search: terms specific to the changed surface plus `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`.  
Preferred approach: bug fixes and proof, no new feature work.  
Rejected approaches: late custom infrastructure, broad refactor, hidden behavior changes.  
License/dependency status: verify all dependencies and licenses.  
Callback reachability: depends on fix; audit each changed path.  
Preparation required outside callback: all new state.  
Operations forbidden in callback: full banned list remains.  
Tests required: full suite, guardrails, manual gates as available.  
Audit required before release: full real-time audit.

Tests to run:

- clean Debug build
- clean Release build if feasible
- guardrail scanner
- full test suite
- fixture tests
- UI smoke
- local monitor tests
- BlackHole tests if available
- DVS/Dante manual tests if claiming Dante-ready
- Sonic Sphere physical tests if claiming Speaker-proven

Manual verification:

- release checklist with explicit labels: Local-ready, Multichannel-ready, Dante-ready, Speaker-proven

Real-time audit requirement:

- Required before release candidate.

Stop conditions:

- Any failed guardrail.
- Any unresolved callback-safety uncertainty.
- Any unverified production claim.

Completed Phase 17 implementation note:

- Added `tests/rt/PlaybackEngineHardeningTest.cpp` to exercise existing prepared-source 1:1 and mono monitor render loops in memory and report average render time plus resident-memory observations.
- Added the hardening test to `scripts/run_tests.sh`.
- Added `scripts/run_release_candidate_hardening.sh` to compose production preflight, local qualification, full suite, fixture verification, realtime guardrail, Debug build, Release build, and release-candidate artifacts.
- Added `docs/testing/release-candidate-hardening.md` to document evidence, release-label rules, known manual gaps, and stop conditions.
- The generated hardening report keeps the public release label `not assigned` because user-file playback, transport UI, local monitor proof, virtual-device capture, Dante proof, and speaker proof are not all present.
- No product feature, transport, capture engine, device-selection flow, custom timing framework, or runtime dependency was added.

## 13. Release Gates

Basic release can be called acceptable only when:

- mono WAV plays through built-in output
- stereo WAV plays through mono downmix
- multichannel WAV plays through mono downmix
- 32-channel WAV plays 1:1 to a 32+ channel Core Audio device
- source wider than 32 channels ignores above-32 in 1:1 and warns
- source wider than 32 channels contributes all readable channels to mono downmix when safe
- 32-file multi-mono folder plays 1:1 to a 32+ channel device
- mixed bit-depth multi-mono folders are rejected
- mismatched sample counts are rejected for 1:1
- 32-channel meter is always visible
- mono downmix meter is always visible
- any Core Audio output device can be selected
- output channel count is visible
- insufficient output channels block 1:1
- volume works with smoothing
- bit-perfect status is accurate
- sample-rate mismatch does not block playback solely due to mismatch
- SRC/not-bit-perfect status is visible when rates differ
- mismatched-rate playback does not run at wrong speed or pitch
- no dedicated custom SRC is required in basic release
- sidecar metadata displays read-only
- album art placeholder displays
- expanded metadata tray displays full sidecar details
- callback passes guardrails
- UI stays responsive during load/playback
- unsupported sources fail clearly and do not crash

Completed release-gate audit implementation note:

- Added `scripts/run_release_gate_audit.sh` to run the release-candidate hardening bundle and generate a basic release-gate matrix.
- Added `docs/testing/basic-release-gate-audit.md` to document the audit, proof-lane rules, expected blocked gates, and stop conditions.
- The generated audit keeps the public release label unassigned and reports the current evidence label as `Headless-buffer-proven`.
- The audit explicitly blocks a basic user playback release while UI file loading, runtime user-file playback, output-mode switching, device selection, expanded metadata tray, local monitor evidence, virtual-device capture, Dante route proof, and Sonic Sphere physical proof are absent.
- No playback behavior, capture engine, device-selection UI, custom SRC, custom transport, custom CoreAudio backend, or dependency was added.

## 14. Manual Dante/Sonic Sphere Production Gate

DVS/Sonic Sphere physical output cannot be proven by local automated tests alone.

Separate truths:

- local app meters
- source validation
- output-bus/capture meters
- Core Audio device visibility
- DVS availability
- Dante Controller subscriptions
- Dante clock health
- physical speaker or trusted capture output

Minimum evidence for Dante-ready:

- DVS visible to macOS/Core Audio
- DVS visible to Wave Relay
- DVS configured for at least 32 x 32 channels
- DVS production rate normally 48 kHz
- Dante Controller route export
- DVS and receiver in same clock domain
- subscriptions from DVS channels 1-31 to intended receiver channels 1-31
- 31-channel channel walk with expected app meters

Minimum evidence for Speaker-proven:

- physical or trusted capture verification for channels 1-30
- LFE verification on channel 31
- 30-minute soak with no dropouts, clock warnings, unexpected mutes, or increasing memory trend

## 15. Risks And Mitigations

- Risk: Codex implements custom audio infrastructure too early. Mitigation: Reuse Decision before every audio milestone and explicit hard bans.
- Risk: callback accidentally gains allocation, logging, file I/O, UI, or parsing. Mitigation: scanner, audit gates, small milestones, and registry review.
- Risk: meters get mistaken for speaker proof. Mitigation: separate Local-ready, Multichannel-ready, Dante-ready, and Speaker-proven labels.
- Risk: high-channel Core Audio count is inferred incorrectly. Mitigation: verify stream configuration, especially for 30/31/32-channel paths.
- Risk: sample-rate mismatch silently changes speed/pitch. Mitigation: JUCE SRC path audit and persistent SRC/not-bit-perfect status.
- Risk: sidecar metadata silently changes production routing. Mitigation: basic release uses labels/display only; remap requires future explicit mode and ADR.
- Risk: parser/dependency licenses are unclear. Mitigation: dependency review before YAML/XML/libsndfile/external SRC adoption.
- Risk: late feature additions destabilize release. Mitigation: release candidate phase is hardening only.

Completed risks-and-mitigations audit implementation note:

- Added `scripts/run_risk_mitigation_audit.sh` to run the basic release-gate audit and generate a risk-control matrix.
- Added `docs/testing/risk-mitigation-audit.md` to document evidence sources, classification rules, expected current result, and stop conditions.
- The generated audit keeps the public release label unassigned and classifies each section 15 risk as controlled, active-watch, or blocked-by-missing-runtime-proof.
- The audit explicitly keeps runtime release readiness blocked by missing user playback workflow, device-selection UI, UI smoke, local monitor proof, virtual-device capture, Dante route proof, and Sonic Sphere physical proof.
- No runtime audio behavior, playback feature, proof-lane weakening, parser dependency, custom SRC, custom transport, custom CoreAudio backend, Dante automation, capture engine, or release-label assignment was added.

## 16. Codex Execution Rules

For every future milestone:

1. Read `AGENTS.md`.
2. Inspect current files before editing.
3. Identify thread ownership.
4. Write the Reuse Decision in the task notes or changed doc.
5. Update `docs/rt/audio_surface_registry.md`.
6. Update `docs/rt/thread_map.md` if ownership changes.
7. Add or update ADRs for significant architecture/dependency decisions.
8. Make the smallest implementation change.
9. Run relevant tests.
10. Run `scripts/check_rt_audio.sh`.
11. Run `scripts/build_debug_macos.sh` once the JUCE project exists.
12. Stop on failure instead of proceeding.
13. Report files changed, registry entries, reuse decision, JUCE/external libraries, real-time impact, callback-safety status, dependency/license status, tests, guardrails, and uncertainties.

Do not continue to a later milestone just because the current one is easy. The point of this package is to keep Wave Relay boring, reliable, inspectable, and safe.

Completed Codex execution-rules audit implementation note:

- Added `scripts/run_codex_execution_rules_audit.sh` to run the risk-and-mitigation audit and generate a section 16 execution-rule matrix.
- Added `docs/testing/codex-execution-rules-audit.md` to document evidence sources, expected current result, and stop conditions.
- The generated audit keeps the public release label unassigned and marks each execution rule as passing only when a concrete evidence path exists.
- The audit explicitly closes the current 20-slice work-package trail without implementing user playback, device selection, output-mode UI, virtual-device capture, Dante route proof, Sonic Sphere physical proof, or any future milestone.
- No runtime audio behavior, product feature, weakened stop condition, parser dependency, custom SRC, custom transport, custom CoreAudio backend, Dante automation, capture engine, or release-label assignment was added.
