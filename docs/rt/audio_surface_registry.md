# Audio Surface Registry

## Purpose

This file is the current inventory of everything in this repository that can affect audio correctness, real-time safety, callback behavior, device I/O, metering, transport, routing, DSP, or telemetry.

It exists so a human reviewer can quickly answer:

- What touches audio?
- What is reachable from the audio callback?
- What thread owns it?
- Did we use JUCE, an existing project pattern, or an approved library?
- Where did Codex write custom code?
- What is risky?
- What must be tested?

This is not a changelog. Update existing entries when behavior changes.

## Required Update Rule

Any task touching audio must update this file.

Update an existing entry when modifying an existing audio surface.

Add a new entry before implementation when introducing a new:

- audio callback path
- real-time kernel component
- DSP processor
- file playback component
- transport
- meter
- telemetry path
- lock-free queue
- atomic/seqlock/latest-value handoff
- routing or gain matrix
- renderer
- spatial engine
- sample-rate conversion path
- FFT/convolution path
- CoreAudio/device I/O path
- plugin parameter path
- audio dependency
- audio test fixture
- real-time guardrail

## Status Values

Use one of:

- `planned`
- `active`
- `deprecated`
- `removed`
- `blocked`

## Real-Time Risk Values

Use one of:

- `low`: bounded, preallocated, no callback-dangerous operations, simple thread ownership.
- `medium`: callback-reachable or thread-handoff complexity exists, but pattern is known and bounded.
- `high`: callback-reachable custom code, external dependency, device I/O complexity, routing complexity, or uncertain callback behavior.
- `blocked`: missing reuse decision, missing license review, missing tests, or missing reference index.

## Reuse Decision Values

Use one of:

- `existing-project-pattern`
- `JUCE`
- `approved-library`
- `standard`
- `study-only-reference`
- `custom-trivial-bounded`
- `custom-approved`
- `blocked`

## Registry Index

- `AUD-001`: Audio callback boundary
- `AUD-002`: Real-time kernel or processor core
- `AUD-003`: UI-to-audio parameter handoff
- `AUD-004`: File, media, or preset loading path
- `AUD-005`: Meter or telemetry publication
- `AUD-006`: Audio documentation and guardrails

## AUD-001: Audio Callback Boundary

Purpose:

- Tracks the JUCE audio callback boundary that future playback code must keep thin.

Status:

- `blocked`

Files:

- No callback source files exist yet.

Callback reachable:

- no

Callback entry points:

- none found

Thread ownership:

- UI thread: none implemented.
- Audio thread: none implemented.
- Background thread: none implemented.

Reuse decision:

- `blocked`

JUCE classes or patterns:

- Future work must use the appropriate JUCE application or plugin callback lifecycle.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioAppComponent`, `AudioProcessor`, `getNextAudioBlock`, `processBlock`, `prepareToPlay`, `releaseResources`

Dependency/license status:

- No dependency added.

Allowed callback operations:

- None implemented.

Forbidden callback operations:

- See `docs/rt/realtime_contract.md`.

Preparation required outside callback:

- Generate or import the JUCE project.
- Write a Reuse Decision for the selected callback shape before adding audio implementation.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- Confirm callback entry points after `.jucer` and source files exist.

Real-time risk:

- `blocked`

Last audited:

- 2026-06-13

Notes:

- This checkout currently contains a PRD and setup guardrails only.

## AUD-002: Real-Time Kernel Or Processor Core

Purpose:

- Reserves ownership for callback-reachable realtime processing once implementation begins.

Status:

- `planned`

Files:

- `Source/rt/README.md`

Callback reachable:

- no

Callback entry points:

- none found

Thread ownership:

- UI thread: none implemented.
- Audio thread: future realtime kernel only.
- Background thread: none implemented.

Reuse decision:

- `blocked`

JUCE classes or patterns:

- Future work must prefer JUCE DSP and audio-source idioms before custom code.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `ProcessorChain`, `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`, `AbstractFifo`

Dependency/license status:

- No dependency added.

Allowed callback operations:

- Future bounded preallocated DSP only.

Forbidden callback operations:

- Allocation, locks, I/O, logging, UI calls, networking, parsing, filesystem access, and blocking waits.

Preparation required outside callback:

- Decide the realtime kernel boundary.
- Add C++ source through `.jucer` and Projucer resave.
- Update this registry entry before implementation.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- Not available until implementation exists.

Real-time risk:

- `blocked`

Last audited:

- 2026-06-13

Notes:

- Folder exists only as setup structure.

## AUD-003: UI-To-Audio Parameter Handoff

Purpose:

- Tracks future handoff between controls and callback-safe audio state.

Status:

- `planned`

Files:

- `Source/ui/README.md`

Callback reachable:

- no

Callback entry points:

- none found

Thread ownership:

- UI thread: future controls and display state.
- Audio thread: future simple atomics or preallocated handoff only.
- Background thread: none implemented.

Reuse decision:

- `blocked`

JUCE classes or patterns:

- Future work must prefer JUCE attachments, atomics, and established JUCE parameter patterns where applicable.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `AudioProcessorValueTreeState`, `SliderAttachment`, `ButtonAttachment`, `atomic`, `SPSC`, `lock-free`, `latest value`

Dependency/license status:

- No dependency added.

Allowed callback operations:

- Future simple atomic reads or bounded preallocated handoff only.

Forbidden callback operations:

- UI calls, locks, allocation, parser calls, file I/O, logging, and blocking waits.

Preparation required outside callback:

- Define parameter ownership and smoothing before callback use.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- Not available until UI and audio implementation exists.

Real-time risk:

- `blocked`

Last audited:

- 2026-06-13

Notes:

- No UI implementation exists yet.

## AUD-004: File, Media, Or Preset Loading Path

Purpose:

- Tracks future WAV-family file and multi-mono folder loading.

Status:

- `planned`

Files:

- `wave-relay-prd-juce-src-roadmap.md`

Callback reachable:

- no

Callback entry points:

- none found

Thread ownership:

- UI thread: future file chooser and user selection.
- Audio thread: future playback must receive prepared reader/buffer state only.
- Background thread: future file I/O, decoding, validation, metadata, and sidecar work.

Reuse decision:

- `blocked`

JUCE classes or patterns:

- Future work must prefer `AudioFormatManager`, `AudioFormatReader`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread` before custom playback code.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioFormatManager`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `SRC`, `CoreAudio`

Dependency/license status:

- No dependency added.

Allowed callback operations:

- Future prepared playback reads only if proven callback safe through a Reuse Decision.

Forbidden callback operations:

- File chooser use, file I/O, decoding setup, metadata lookup, sidecar parsing, directory scans, logging, allocation, locks, and blocking waits.

Preparation required outside callback:

- Resolve files, validate channel counts, prepare readers, and publish immutable state outside the callback.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- Future playback tests with single interleaved WAV-family files and multi-mono folders.

Real-time risk:

- `blocked`

Last audited:

- 2026-06-13

Notes:

- Requirements exist in the PRD, but no implementation exists yet.

## AUD-005: Meter Or Telemetry Publication

Purpose:

- Tracks future 32-channel meter, mono downmix meter, and possible telemetry publication.

Status:

- `planned`

Files:

- `wave-relay-prd-juce-src-roadmap.md`

Callback reachable:

- no

Callback entry points:

- none found

Thread ownership:

- UI thread: future meter rendering and display polling.
- Audio thread: future bounded peak/RMS collection only.
- Background thread: future telemetry transport if approved, never from callback.

Reuse decision:

- `blocked`

JUCE classes or patterns:

- Future work must prefer simple bounded sample scans, JUCE math helpers, or approved metering patterns before custom ballistics.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `VU`, `PPM`, `LUFS`, `R128`, `true peak`, `dBTP`, `BallisticsFilter`, `Decibels`, `FloatVectorOperations`

Dependency/license status:

- No dependency added.

Allowed callback operations:

- Future bounded peak scanning or simple atomics only after a Reuse Decision.

Forbidden callback operations:

- UI drawing, logging, allocation, locks, networking, IPC, JSON parsing, and blocking waits.

Preparation required outside callback:

- Define meter semantics, handoff shape, and any telemetry transport outside callback.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- Future visual meter and telemetry checks when implementation exists.

Real-time risk:

- `blocked`

Last audited:

- 2026-06-13

Notes:

- No meter or telemetry implementation exists yet.

## AUD-006: Audio Documentation And Guardrails

Purpose:

- Tracks the setup docs, reuse gate, registry discipline, ADR template, and realtime scanner.

Status:

- `active`

Files:

- `AGENTS.md`
- `docs/rt/realtime-audio-code-library-index.md`
- `docs/rt/realtime_contract.md`
- `docs/rt/codex_workflow.md`
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`
- `docs/rt/first_setup_verification.md`
- `docs/work-packages/wave-relay-implementation-work-package.md`
- `docs/rt/adr/README.md`
- `docs/rt/adr/template.md`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `Source/rt/README.md`
- `Source/ui/README.md`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: no runtime ownership.
- Audio thread: no runtime ownership.
- Background thread: no runtime ownership.

Reuse decision:

- `standard`

JUCE classes or patterns:

- Projucer `.jucer` source-of-truth workflow is documented for future source changes.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `CoreAudio`, `SPSC`, `lock-free`, `VU`, `PPM`, `LUFS`, `R128`, `true peak`, `SRC`, `FFT`, `VBAP`, `DBAP`, `MBAP`, `SOFA`, `HRTF`

Dependency/license status:

- No dependency added.

Allowed callback operations:

- None. This entry is docs and scripts only.

Forbidden callback operations:

- Not applicable to docs-only setup; future callback code remains governed by `docs/rt/realtime_contract.md`.

Preparation required outside callback:

- Keep docs and scripts current as audio surfaces are added.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`

Manual verification:

- Confirm future generated project state and runtime behavior separately.

Real-time risk:

- `low`

Last audited:

- 2026-06-13

Notes:

- This setup adds no product audio behavior.
