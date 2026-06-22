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
- `AUD-004`: File, media, playback preparation, or preset loading path
- `AUD-005`: Meter or telemetry publication
- `AUD-006`: Audio documentation and guardrails
- `AUD-007`: JUCE project skeleton and build harness
- `AUD-008`: Core Audio device status and selection
- `AUD-009`: Internal 32-channel channel-walk test signal
- `AUD-010`: Deterministic generated fixtures
- `AUD-011`: 1:1 prepared-source playback router
- `AUD-012`: Mono monitor playback mode
- `AUD-013`: Master volume and playback truth status
- `AUD-014`: Read-only metadata sidecar display
- `AUD-015`: Single-window status, warning, and meter UI composition
- `AUD-016`: CSV validation report diagnostics
- `AUD-017`: Local multichannel qualification evidence
- `AUD-018`: Manual Dante/Sonic Sphere production gate
- `AUD-019`: Release candidate hardening evidence
- `AUD-020`: Basic release gate audit evidence
- `AUD-021`: Risk and mitigation audit evidence
- `AUD-022`: Codex execution rules audit evidence
- `AUD-023`: User playback feature batch work package
- `AUD-024`: Playback state graph UI/background contract
- `AUD-025`: User workflow smoke and responsiveness evidence
- `AUD-026`: Local qualification and proof-lane evidence

## AUD-001: Audio Callback Boundary

Purpose:

- Tracks the JUCE audio callback boundary that future playback code must keep thin.

Status:

- `active`

Files:

- `Source/Main.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `Source/rt/AudioKernel.h`
- `Source/rt/AudioKernel.cpp`
- `Source/rt/PlaybackEngine.h`
- `Source/rt/PlaybackEngine.cpp`
- `Source/rt/InternalTestSignal.h`
- `Source/rt/InternalTestSignal.cpp`
- `Source/ui/DeviceStatusModel.h`
- `Source/ui/DeviceStatusModel.cpp`

Callback reachable:

- yes

Callback entry points:

- `WaveRelayAudioComponent::prepareToPlay`
- `WaveRelayAudioComponent::getNextAudioBlock`
- `WaveRelayAudioComponent::releaseResources`

Thread ownership:

- UI thread: constructs `WaveRelayAudioComponent`, configures JUCE `AudioDeviceManager`, registers `AudioSourcePlayer`, and formats display-only device status.
- Audio thread: JUCE `AudioSourcePlayer` invokes the audio-source callbacks and the callback delegates to `PlaybackEngine`.
- Background thread: none implemented.

Reuse decision:

- `JUCE AudioDeviceManager + AudioSourcePlayer + AudioSource`

JUCE classes or patterns:

- `juce::AudioDeviceManager`
- `juce::AudioSourcePlayer`
- `juce::AudioSource`
- `juce::AudioSourceChannelInfo`

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioAppComponent`, `AudioDeviceManager`, `AudioSourcePlayer`, `AudioSource`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio render callback constraints`, `getNextAudioBlock`, `processBlock`, `prepareToPlay`, `releaseResources`

Dependency/license status:

- Adds JUCE `juce_audio_basics` and `juce_audio_devices` modules from `/Users/jeremyguillory/Documents/vibecode-JUCE/modules`.
- Shared realtime index notes JUCE 8+ is AGPL-3.0/commercial.
- No external dependency added.

Allowed callback operations:

- Null-buffer check.
- Bounded delegation to `AudioKernel::renderSilence`.
- Bounded delegation to `PlaybackEngine::renderOneToOne`.
- Bounded delegation to `AudioKernel::renderChannelWalkTestSignal` only when an explicit development/test gate enables it.
- Bounded writes to provided output channels.
- Pulling an already-prepared, audited `juce::PositionableAudioSource` only after source setup, start/stop, seek, and active-output checks happen outside callback.

Forbidden callback operations:

- See `docs/rt/realtime_contract.md`.

Preparation required outside callback:

- Projucer resave for project structure and module changes.
- JUCE device-manager initialization and callback registration happen outside the callback.
- Device status enumeration, device-list scanning, channel-count display, and DVS/BlackHole name hints happen outside the callback.
- Playback source configuration, source lifetime, active output counts, stop-reset, seek, and future routing/metering state must be prepared outside the callback; Play/Pause use atomic intent only.
- JUCE callback-device release uses `PlaybackEngine::releaseAudioDeviceResources`, which releases device/scratch/meter resources without clearing the prepared decoded-memory source handoff.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`

Manual verification:

- Launch the app and verify silence when no prepared source is configured.
- Confirm output-device selection and status display remain UI-side only and are not called from the audio callback.

Real-time risk:

- `medium`

Last audited:

- 2026-06-13

Notes:

- This callback boundary outputs silence when no prepared source is configured.
- `WaveRelayAudioComponent` also owns display-only device status collection on the UI side; that code is not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- `releaseResources` is non-destructive for prepared runtime source lifetime; explicit source clear/replacement remains the destructive path.

## AUD-002: Real-Time Kernel Or Processor Core

Purpose:

- Reserves ownership for callback-reachable realtime processing once implementation begins.

Status:

- `active`

Files:

- `Source/rt/README.md`
- `Source/rt/AudioKernel.h`
- `Source/rt/AudioKernel.cpp`
- `Source/rt/PlaybackEngine.h`
- `Source/rt/PlaybackEngine.cpp`
- `Source/rt/InternalTestSignal.h`
- `Source/rt/InternalTestSignal.cpp`
- `tests/rt/AudioKernelSilenceTest.cpp`
- `tests/rt/InternalTestSignalChannelWalkTest.cpp`
- `tests/rt/PlaybackEngineOneToOneTest.cpp`

Callback reachable:

- yes

Callback entry points:

- `WaveRelayAudioComponent::getNextAudioBlock`

Thread ownership:

- UI thread: no ownership of kernel internals after construction; future playback setup may configure `PlaybackEngine` only outside the callback.
- Audio thread: `AudioKernel::renderSilence` is callback-reachable. `AudioKernel::renderChannelWalkTestSignal` is callback-safe test infrastructure but is not enabled by the app's default callback path.
- Audio thread: `PlaybackEngine::renderOneToOne` is callback-reachable and owns bounded 1:1 channel routing for already-prepared sources.
- Background thread: none implemented.

Reuse decision:

- `JUCE callback lifecycle with bounded custom silence kernel, bounded internal channel-walk generator, and bounded 1:1 prepared-source router`

JUCE classes or patterns:

- `juce::AudioSource`
- `juce::AudioSourcePlayer`
- `juce::AudioSourceChannelInfo`
- `juce::PositionableAudioSource`
- `juce::AudioBuffer`
- Raw output-channel pointers are obtained from JUCE's provided audio buffer and cleared by the kernel.
- The channel-walk test signal uses the same raw output-channel pointer surface and does not add a separate audio bus.
- The playback router uses a preallocated JUCE `AudioBuffer<float>` scratch buffer and bounded raw output-channel copies.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `AudioSource`, `PositionableAudioSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, `AudioTransportSource`, `AudioSourcePlayer`, `ProcessorChain`, `SmoothedValue`, `AbstractFifo`, `CoreAudio render callback constraints`, `Sonic Sphere`, `30.1`, `Dante`, `BlackHole`, `channel walk`, `test signal`

Dependency/license status:

- JUCE `juce_audio_basics` and `juce_audio_devices` are added.
- No external dependency added.

Allowed callback operations:

- Bounded output-channel iteration.
- Bounded sample writes to zero.
- Bounded channel-walk test-signal writes when explicitly invoked by development/test code.
- Bounded 1:1 copy from preallocated scratch audio to output channels 1 through 32.
- Blocking 1:1 playback to silence when active output capacity is insufficient or the callback block exceeds prepared scratch capacity.

Forbidden callback operations:

- Allocation, locks, I/O, logging, UI calls, networking, parsing, filesystem access, and blocking waits.

Preparation required outside callback:

- Kernel source is added through `.jucer` and Projucer resave.
- Channel-walk phase increments, channel count, amplitude, and schedule are prepared before rendering.
- `PlaybackEngine` scratch buffers are allocated in `prepare`, outside render.
- Prepared source pointer, source channel count, active output count, start/stop, and seek are configured outside callback.
- Future file-backed source lifetime and buffering must be proven outside callback before being consumed by this router.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`

Manual verification:

- Launch the app and verify silence only.

Real-time risk:

- `medium`

Last audited:

- 2026-06-13

Notes:

- The kernel does not allocate, lock, perform I/O, log, parse, call UI, or touch device configuration.
- The default app callback reaches `PlaybackEngine`; with no prepared source configured it renders silence.
- The internal channel-walk generator is development/test infrastructure and must not be presented as production routing proof without a later capture or hardware gate.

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

## AUD-004: File, Media, Playback Preparation, Or Preset Loading Path

Purpose:

- Tracks future WAV-family file loading, multi-mono folder loading, and prepared playback state before transport/callback connection.

Status:

- `active-validation-and-preparation-only`

Files:

- `wave-relay-prd-juce-src-roadmap.md`
- `WaveRelay.jucer`
- `JuceLibraryCode/JuceHeader.h`
- `JuceLibraryCode/include_juce_audio_formats.cpp`
- `JuceLibraryCode/include_juce_audio_formats.mm`
- `Builds/MacOSX/Wave Relay.xcodeproj/project.pbxproj`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `Source/ui/SourceValidation.h`
- `Source/ui/SourceValidation.cpp`
- `Source/ui/PlaybackPreparation.h`
- `Source/ui/PlaybackPreparation.cpp`
- `tests/ui/SourceValidationTest.cpp`
- `tests/ui/PlaybackPreparationTest.cpp`
- `scripts/run_tests.sh`
- `docs/rt/adr/0006-source-validation-uses-juce-readers.md`
- `docs/rt/adr/0007-juce-playback-preparation-architecture.md`
- `docs/rt/adr/0013-background-source-preparation-ownership.md`
- `docs/rt/adr/0014-prepared-memory-source-handoff-audit.md`
- `docs/rt/adr/0015-runtime-decoded-memory-source-connection.md`
- `docs/rt/adr/0016-quiesced-memory-source-transport-controls.md`
- `docs/rt/adr/0018-playback-progress-and-flexible-channel-token-import.md`
- `docs/testing/gate7-prepared-source-handoff-audit.md`
- `docs/testing/gate8-runtime-playback-connection-artifacts.md`
- `docs/testing/gate8-runtime-transport-controls-artifacts.md`
- `docs/testing/playback-ux-fix-artifacts.md`

Callback reachable:

- no

Callback entry points:

- none found

Thread ownership:

- UI thread: async file chooser launch/result handling, selected-source display state, immediate preparing snapshots, current completion application, source warning display, and validation-report source snapshots.
- Audio thread: no ownership of validation/decode; the decoded memory source created here may later be installed through AUD-011/AUD-012.
- Background thread: source validation, flexible `CH###` folder scans, prepared value-state construction, full source decode into memory, stale-result suppression, future metadata sidecar discovery, album-art path checks, and seek/reset preparation before user-facing long operations.

Reuse decision:

- `JUCE FileChooser for UI-side source selection plus JUCE AudioFormatManager + AudioFormatReader for background source validation/decode and prepared value-state; request-id replacement/cancel semantics for stale results; U3/U4 accept only decoded juce::MemoryAudioSource with quiesced callback handoff for runtime source install`

JUCE classes or patterns:

- `juce::AudioFormatManager`
- `juce::AudioFormatReader`
- `juce::WavAudioFormat` through `registerBasicFormats`
- `juce::FileChooser`
- `juce::MemoryAudioSource` for the only U3/U4-approved callback source shape.
- `juce::AudioFormatReaderSource` evaluated and rejected for direct file-backed callback pull.
- `juce::AudioTransportSource` evaluated and rejected for direct callback pull because of callback locking.
- `juce::BufferingAudioSource` evaluated and rejected for direct callback pull because of callback/buffer-range locking.
- `juce::TimeSliceThread` evaluated as a background helper, not callback approval.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `FileChooser`, `MessageManager::callAsync`, `AudioFormatManager`, `AudioFormatReader`, `WavAudioFormat`, `MemoryAudioSource`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `AbstractFifo`, `AudioBuffer`, `SPSC`, `lock-free`, `CHOC SPSC FIFO`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`, `SRC`, `CoreAudio`, `metadata`, `JSON`, `XML`, `YAML`, `CH###`, `multi-mono`

Dependency/license status:

- Adds JUCE `juce_audio_formats` to the project. JUCE license remains AGPLv3/commercial under the existing JUCE dependency.
- No `libsndfile`, CHOC, rigtorp, moodycamel, or other external file-I/O/queue dependency added.

Allowed callback operations:

- None from this feature.
- Prepared playback reads only through the U3/U4-approved decoded `juce::MemoryAudioSource` shape with quiesced handoff once installed by AUD-011/AUD-012.

Forbidden callback operations:

- File chooser use, file I/O, decoding setup, metadata lookup, sidecar parsing, directory scans, logging, allocation, locks, and blocking waits.

Preparation required outside callback:

- Resolve files and folders.
- Launch and complete file/folder chooser interactions.
- Create JUCE readers.
- Decode selected source PCM into a JUCE memory buffer before callback exposure.
- Discover source channel counts, sample frames, sample rate, and bit depth.
- Enforce deterministic multi-mono ordering from exactly one unambiguous `CH###` token anywhere in each WAV-family filename stem.
- Reject missing, duplicate, gapped, or ambiguous `CH###` tokens, mismatched sample counts, mixed bit depths, and mixed sample rates until SRC alignment is implemented.
- Surface warnings for source channels above CH031 in 1:1 mode.
- Publish preparing/completed/failed/cancelled/stale preparation snapshots.
- Ignore stale worker completions when a newer source selection exists.
- Keep UI mutation on the message-thread completion path.
- Keep metadata sidecar discovery, album-art path checks, future image decode, and future source construction on the background/preparation lane.
- Model prepared playback as value-state only.
- Create `juce::MemoryAudioSource` instances, decoded-buffer ownership, quiesced source-handoff state, seek/reset snapshots, and underrun/end-of-source policy outside the callback.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`
- `tests/ui/SourceValidationTest.cpp`
- `tests/ui/PlaybackPreparationTest.cpp`

Manual verification:

- Launch the app, use `Open WAV file`, and confirm source status updates to decoded-memory ready/stopped without audible playback.
- Use `Open CH### folder` and confirm flexible `CH###` token validation/decode completes without UI freeze and does not start playback.
- Audible playback can be started by transport controls after decoded-memory preparation, subject to output capacity and sample-rate truth status.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This phase validates selected single-file and multi-mono folder source metadata on the background preparation path and models prepared playback state only.
- `PlaybackPreparation` now decodes valid selected sources into shared memory buffers on the background path.
- `PlaybackPreparation` approves only decoded `MemoryAudioSource` callback pull with quiesced source handoff; direct file-backed `AudioFormatReaderSource`, `AudioTransportSource`, and `BufferingAudioSource` callback pulls are rejected.
- 32+ channel sources validate with a warning that 1:1 mode will ignore channels above CH031.
- Multi-mono validation accepts a single unambiguous `CH###` token anywhere in the filename stem, requires deterministic contiguous `CH001`... ordering, and runs outside the message/audio callbacks in the app source-open workflow.
- U2 adds request-id replacement/cancel behavior; stale preparation completions are ignored.
- U3 records Gate 7 callback-source acceptance for decoded memory only.
- U4 records Gate 8 stopped runtime source install through the decoded-memory owner and quiesced handoff.

## AUD-005: Meter Or Telemetry Publication

Purpose:

- Tracks the fixed source/file meter surface of CH001-CH030 plus LFE, the Mono Monitor Out meter, graphical meter-row display, and possible future telemetry publication.

Status:

- `active`

Files:

- `Source/rt/MeterHandoff.h`
- `Source/rt/MeterHandoff.cpp`
- `Source/rt/PlaybackEngine.h`
- `Source/rt/PlaybackEngine.cpp`
- `Source/ui/MeterDisplayModel.h`
- `Source/ui/MeterDisplayModel.cpp`
- `Source/ui/MeterStripComponent.h`
- `Source/ui/MeterStripComponent.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `tests/rt/MeterHandoffTest.cpp`
- `tests/ui/MeterDisplayModelTest.cpp`
- `docs/rt/adr/0009-bounded-latest-peak-meter-handoff.md`
- `docs/rt/adr/0021-source-file-meter-surface.md`
- `scripts/run_tests.sh`

Callback reachable:

- yes

Callback entry points:

- `WaveRelayAudioComponent::getNextAudioBlock`
- `PlaybackEngine::renderOneToOne`
- `MeterHandoff::publishSilence`
- `MeterHandoff::publishLatest`

Thread ownership:

- UI thread: `WaveRelayAudioComponent::timerCallback` polls snapshots, updates the graphical `MeterStripComponent`, and uses `MeterDisplayModel` for compact display text.
- Audio thread: `PlaybackEngine` publishes bounded latest-value source/file and mono meter stats after pulling the prepared source block, or silence stats for blocked/stopped paths.
- Background thread: future telemetry transport if approved, never from callback.

Reuse decision:

- Bounded source RMS/peak/clip/non-finite latest-value handoff using fixed atomics, JUCE `AudioBuffer<float>` scratch storage, prepared JUCE RMS ballistics, UI-side `juce::Decibels` formatting, and JUCE `Component::paint` rendering with continuous RMS rails, peak markers, dB ticks, and clip caps.

JUCE classes or patterns:

- `juce::AudioBuffer<float>` for prepared-source scratch samples.
- `juce::dsp::BallisticsFilter<float>` in RMS mode for source/file and mono activity values.
- `juce::Decibels` for UI-side dB text formatting.
- `juce::Timer` for display-cadence UI polling.
- `juce::Component::paint` for the UI-thread-only graphical Source CH001-CH030 plus LFE plus Mono meter row, including continuous RMS body fill, peak line display, sparse odd-number source labels, fixed dB tick marks, and clip/non-finite indicators.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `VU`, `PPM`, `LUFS`, `R128`, `BS.1770`, `true peak`, `dBTP`, `BallisticsFilter`, `Decibels`, `FloatVectorOperations`, `Component::paint`, `Timer`, `SPSC`, `seqlock`, `latest value`, `CHOC SPSC FIFO`

Dependency/license status:

- No external dependency added.
- Existing JUCE dependency only; shared realtime index notes JUCE 8+ is AGPL-3.0/commercial.
- Existing JUCE DSP module added for `juce::dsp::BallisticsFilter`.
- CHOC SPSC FIFO was searched but not added.

Allowed callback operations:

- Clear output buffers.
- Bounded scan of up to 31 fixed prepared-source scratch slots for source/file RMS, peak, and clip display, publishing silence for missing source slots.
- Bounded scan of readable prepared-source scratch channels for mono monitor RMS/peak, including source channels above the visible source-meter surface.
- Simple absolute-value peak, JUCE RMS ballistics, clip-threshold count, non-finite count, and atomic stores/fetch-adds.

Forbidden callback operations:

- UI drawing, UI label updates, string formatting, dB formatting, logging, allocation, locks, file I/O, device enumeration, networking, IPC, JSON parsing, telemetry transport setup, custom VU/PPM/LUFS/true-peak calculations, and blocking waits.

Preparation required outside callback:

- Construct fixed meter handoff storage with the playback engine.
- Prepare fixed `juce::dsp::BallisticsFilter` instances outside the callback.
- Allocate/resize source scratch buffers in `prepare` and `setPreparedSource`, outside the callback.
- Configure prepared-source channel counts and active output counts outside the callback.
- Poll and format meter snapshots from the UI thread.
- Paint the graphical meter row on the UI thread only.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`
- `tests/rt/MeterHandoffTest.cpp`
- `tests/ui/MeterDisplayModelTest.cpp`

Manual verification:

- Launch the app and confirm the graphical source/file meter row plus Mono Monitor Out meter is visible.
- With no prepared source configured, meter display should show silence, no clips, and no physical-speaker proof claim.
- Future user-file playback must confirm meter movement separately from DVS subscription and physical Sonic Sphere output.

Real-time risk:

- `medium`

Last audited:

- 2026-06-14

Notes:

- Current graphical bars are RMS source activity indicators; peak/clip/non-finite values remain in the latest snapshot for diagnostics.
- The LFE slot is source channel 31 / CH031 and remains visible but silent when the source has no 31st channel.
- Source/file meters are decoded source activity before hardware-output proof; physical output availability does not suppress active source meters.
- No custom VU, PPM, LUFS, BS.1770, true-peak, dBTP, telemetry transport, SPSC FIFO, seqlock, or network publication exists.
- Meter movement is local software evidence only; it is not Dante subscription proof or physical Sonic Sphere output proof.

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
- `docs/rt/playback_state_graph.md`
- `docs/rt/playback_state_graph_contract.yaml`
- `docs/rt/playback_state_machine_graph.md`
- `docs/rt/first_setup_verification.md`
- `docs/fixtures/generated-fixture-manifest.json`
- `docs/fixtures/generated-fixture-behavior.md`
- `docs/testing/wave-relay-objective-audio-test-gate-plan.md`
- `docs/work-packages/wave-relay-implementation-work-package.md`
- `docs/work-packages/wave-relay-user-playback-feature-batch.md`
- `docs/rt/adr/README.md`
- `docs/rt/adr/template.md`
- `docs/rt/adr/0005-deterministic-fixtures-outside-runtime.md`
- `docs/rt/adr/0019-playback-state-graph-contract.md`
- `scripts/check_rt_audio.sh`
- `scripts/check_playback_state_graph_contract.py`
- `scripts/build_debug_macos.sh`
- `scripts/generate_test_fixtures.sh`
- `scripts/generate_test_fixtures.py`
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

- Not applicable to this documentation and guardrail surface; future callback code remains governed by `docs/rt/realtime_contract.md`.

Preparation required outside callback:

- Keep docs and scripts current as audio surfaces are added.

Tests and guardrails:

- `scripts/check_rt_audio.sh`
- `scripts/check_playback_state_graph_contract.py`
- `scripts/build_debug_macos.sh`
- `scripts/generate_test_fixtures.sh`
- objective per-gate test evidence plan in `docs/testing/wave-relay-objective-audio-test-gate-plan.md`

Manual verification:

- Confirm future generated project state and runtime behavior separately.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This setup adds no product audio behavior.
- `AGENTS.md` currently contains the repo structure, Projucer, realtime callback, reuse-gate, registry, ADR, and final-response rules, with exactly one realtime policy block.
- Phase 1 verification confirms git diff/status is available, realtime guardrails pass, Debug and Release builds pass, and audio implementation remains blocked until the callback milestone.
- First real-time audio audit and Phase 1 skeleton audit are recorded in `docs/rt/first_setup_verification.md`.
- `docs/testing/wave-relay-objective-audio-test-gate-plan.md` maps the shared Sonic Sphere kernel-testing toolkit into Wave Relay-specific objective gate evidence without adding source code or runtime dependencies.
- `docs/work-packages/wave-relay-user-playback-feature-batch.md` is a planned user-playback batch document only. It hard-gates broad folder validation behind background/cancel ownership and hard-gates runtime user-file playback behind exact source-handoff evidence for zero callback file I/O, locks/waits, allocation/free, and lifetime races.

## AUD-007: JUCE Project Skeleton And Build Harness

Purpose:

- Tracks the Projucer-owned GUI skeleton, generated Xcode project, and local build/test/fixture harness.

Status:

- `active`

Files:

- `WaveRelay.jucer`
- `Source/Main.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `Source/rt/AudioKernel.h`
- `Source/rt/AudioKernel.cpp`
- `Source/rt/InternalTestSignal.h`
- `Source/rt/InternalTestSignal.cpp`
- `Source/ui/DeviceStatusModel.h`
- `Source/ui/DeviceStatusModel.cpp`
- `tests/ui/DeviceStatusModelTest.cpp`
- `tests/rt/InternalTestSignalChannelWalkTest.cpp`
- `JuceLibraryCode/`
- `Builds/MacOSX/`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh`
- `scripts/generate_test_fixtures.py`
- `docs/fixtures/generated-fixture-manifest.json`
- `docs/fixtures/generated-fixture-behavior.md`
- `.gitignore`
- `docs/rt/adr/0001-juce-first-project-skeleton.md`

Callback reachable:

- yes

Callback entry points:

- `WaveRelayAudioComponent::prepareToPlay`
- `WaveRelayAudioComponent::getNextAudioBlock`
- `WaveRelayAudioComponent::releaseResources`

Thread ownership:

- UI thread: app/window setup plus audio device-manager setup.
- Audio thread: silence-only JUCE audio-source callback.
- Background thread: none implemented.

Reuse decision:

- `JUCE`

JUCE classes or patterns:

- Projucer `.jucer` source of truth.
- JUCE GUI application skeleton.
- JUCE `AudioDeviceManager` and `AudioSourcePlayer`.
- Generated Xcode macOS project.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `CoreAudio`, `AudioAppComponent`, `AudioDeviceManager`, `AudioSourcePlayer`, `AudioBuffer`, `AudioProcessor`, `prepareToPlay`, `getNextAudioBlock`, `processBlock`

Dependency/license status:

- JUCE modules are loaded from `/Users/jeremyguillory/Documents/vibecode-JUCE/modules`.
- Shared realtime index notes JUCE 8+ is AGPL-3.0/commercial.
- No external dependency added.

Allowed callback operations:

- Silence-only callback operations listed in `AUD-001` and `AUD-002`.

Forbidden callback operations:

- Future callback code remains governed by `docs/rt/realtime_contract.md`.

Preparation required outside callback:

- Projucer resave for project structure changes.
- Scheme discovery and Debug/Release build execution.
- Test and fixture implementation must remain outside app runtime.
- Generated fixture binaries live under ignored `tests/fixtures/generated/`.

Tests and guardrails:

- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh`
- `scripts/check_rt_audio.sh`

Manual verification:

- Confirm there is exactly one generated Xcode project and one intended scheme.
- GUI launch verification is not part of this slice.

Real-time risk:

- `low`

Last audited:

- 2026-06-13

Notes:

- This skeleton now includes a silence-only callback boundary.
- This skeleton also includes a bounded internal channel-walk test-signal foundation.
- The fixture generator now creates deterministic ignored WAV/sidecar fixtures plus tracked manifest docs.
- Product routing, telemetry, and proof/capture automation remain unimplemented.

## AUD-008: Core Audio Device Status And Selection

Purpose:

- Tracks UI-side Core Audio output device facts, output device selection, and high-channel readiness hints.
- Device selection uses JUCE `AudioDeviceManager` on the UI side and does not add callback-reachable device enumeration or reconfiguration.

Status:

- `active`

Files:

- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `Source/ui/DeviceStatusModel.h`
- `Source/ui/DeviceStatusModel.cpp`
- `tests/ui/DeviceStatusModelTest.cpp`
- `tests/ui/PlaybackWorkflowStateMachineTest.cpp`
- `WaveRelay.jucer`
- `Builds/MacOSX/Wave Relay.xcodeproj/project.pbxproj`
- `docs/rt/adr/0003-juce-device-status-first.md`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: `WaveRelayAudioComponent` collects current JUCE device facts, scans available output device names at startup and when `AudioDeviceManager` broadcasts changes, updates the output-device selector, and applies selected output-device changes with `AudioDeviceManager::setAudioDeviceSetup`.
- UI thread: output-device changes stop playback intent, quiesce the callback when a runtime source is connected, update active-output facts, re-evaluate graph policy, and resume only when playback was active before the switch and the new device policy is unblocked.
- Audio thread: no ownership and no calls into the device status model.
- Background thread: none implemented.

Reuse decision:

- `JUCE`

JUCE classes or patterns:

- `juce::AudioDeviceManager`
- `juce::AudioIODevice`
- `juce::AudioIODeviceType`
- `juce::ChangeListener`
- `juce::ComboBox`
- Display-only model/test split in `Source/ui`.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `CoreAudio`, `CoreAudio Device Enumeration`, `Dante Virtual Soundcard`, `DVS`, `CoreAudio multichannel format negotiation`, `BlackHole`, `JUCE`, `AudioDeviceManager`, `AudioIODevice`, `AudioIODeviceType`, `scanForDevices`, `getDeviceNames`, `getOutputChannelNames`, `getActiveOutputChannels`, `getAudioDeviceSetup`, `setAudioDeviceSetup`, `ComboBox`

Dependency/license status:

- Uses existing JUCE modules and Apple/Core Audio runtime exposure through JUCE.
- DVS is treated only as an installed runtime name hint; no Dante SDK or DVS code is vendored.
- BlackHole is treated only as an installed runtime name hint; no BlackHole code is vendored.
- No external dependency added.

Allowed callback operations:

- None for this surface. Device status is not callback-reachable.

Forbidden callback operations:

- Core Audio/JUCE device enumeration.
- `scanForDevices`.
- Device reconfiguration.
- Output-device selector updates.
- `AudioDeviceManager::setAudioDeviceSetup`.
- Device-name scanning.
- UI label updates.
- Logging, allocation, file I/O, parsing, networking, locks, and blocking waits.

Preparation required outside callback:

- Device enumeration and device-list scanning must stay on the UI/background side.
- Output-device selection and device reconfiguration must stay on the UI side.
- Playback intent must be paused/stopped and graph policy re-evaluated after any output-device switch.
- High-channel output status is only a visible-device capability hint until a later direct routing/device-validation milestone proves 31-channel production output.

Tests and guardrails:

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`
- `tests/ui/PlaybackWorkflowStateMachineTest.cpp`

Manual verification:

- Launch the app and confirm the device status label reports built-in output.
- Confirm the output-device dropdown lists available Core Audio output devices.
- Confirm selecting another output device updates device status and resumes only when graph policy allows.
- If installed, confirm BlackHole and DVS are shown only as hints.
- Do not treat a name hint as physical Sonic Sphere proof.

Real-time risk:

- `low`

Last audited:

- 2026-06-13

Notes:

- `DeviceStatusModel` deliberately says `visible` and `hints` rather than proof.
- Device selection is user-facing device-manager setup only; it does not claim Dante routing, virtual-device capture, or physical Sonic Sphere proof.
- Direct Core Audio stream-configuration validation is deferred until JUCE's visible channel counts are proven insufficient for real 31-channel production routing.

## AUD-009: Internal 32-Channel Channel-Walk Test Signal

Purpose:

- Tracks the deterministic internal channel-walk generator used for routing proof tests.
- This is development/test infrastructure, not product playback, user media, routing, or hardware proof.

Status:

- `active`

Files:

- `Source/rt/InternalTestSignal.h`
- `Source/rt/InternalTestSignal.cpp`
- `Source/rt/AudioKernel.h`
- `Source/rt/AudioKernel.cpp`
- `tests/rt/InternalTestSignalChannelWalkTest.cpp`
- `scripts/run_tests.sh`
- `WaveRelay.jucer`
- `Builds/MacOSX/Wave Relay.xcodeproj/project.pbxproj`
- `docs/rt/adr/0004-bounded-internal-channel-walk-test-signal.md`

Callback reachable:

- yes, when explicitly invoked by development/test code.

Callback entry points:

- Future callback use would enter through `WaveRelayAudioComponent::getNextAudioBlock`.
- Current app callback still calls `AudioKernel::renderSilence`.
- Offline tests call `AudioKernel::renderChannelWalkTestSignal` directly.

Thread ownership:

- UI thread: no current runtime control for this generator.
- Audio thread: owns `InternalTestSignal` state if a later explicit test gate invokes it from the callback.
- Background thread: none implemented.

Reuse decision:

- `custom-trivial-bounded`

JUCE classes or patterns:

- Uses the existing JUCE `AudioSource` callback lifecycle and raw output-channel pointer surface established by `AudioKernel`.
- JUCE `AudioBuffer` and `FloatVectorOperations` were searched, but the implementation avoids adding a JUCE DSP dependency for a fixed square-wave channel-walk generator.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Sonic Sphere`, `30.1`, `Dante`, `CoreAudio render callback constraints`, `channel walk`, `test signal`

Dependency/license status:

- Uses existing JUCE project modules only.
- No external dependency added.
- Shared realtime index notes JUCE 8+ is AGPL-3.0/commercial.

Allowed callback operations:

- Bounded clearing of provided output buffers.
- Bounded square-wave sample writes on exactly one active channel per sample frame.
- Bounded phase and channel-schedule counter updates.

Forbidden callback operations:

- Allocation, vector resize, file I/O, logging, formatting, UI calls, device queries, device reconfiguration, networking, parser calls, locks, and blocking waits.

Preparation required outside callback:

- Channel count, samples-per-channel schedule, amplitude, and per-channel phase increments are prepared before rendering.
- Any future UI/runtime gate must publish control state through an approved callback-safe handoff before enabling this generator in the app callback.

Tests and guardrails:

- `tests/rt/InternalTestSignalChannelWalkTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Optional audible/captured channel walk only when a suitable device or BlackHole/DVS capture path exists.
- Physical Dante/Sonic Sphere acceptance remains a separate manual gate.

Real-time risk:

- `medium`

Last audited:

- 2026-06-13

Notes:

- The test uses uneven render block sizes to prove channel boundaries can cross buffers while maintaining exactly one active channel per sample frame.
- The app default remains silence-only.

## AUD-010: Deterministic Generated Fixtures

Purpose:

- Tracks deterministic generated WAV and sidecar fixtures for future source-loading, validation, and routing tests.
- This is scripts/test data only; it is not product file loading, playback, or runtime fixture generation.

Status:

- `active`

Files:

- `scripts/generate_test_fixtures.sh`
- `scripts/generate_test_fixtures.py`
- `scripts/run_tests.sh`
- `.gitignore`
- `docs/fixtures/generated-fixture-manifest.json`
- `docs/fixtures/generated-fixture-behavior.md`
- `tests/fixtures/generated/` (ignored generated output)
- `docs/rt/adr/0005-deterministic-fixtures-outside-runtime.md`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: no ownership.
- Audio thread: no ownership.
- Background thread: no runtime worker. Fixture generation runs only as an offline script/test step.

Reuse decision:

- `standard`

JUCE classes or patterns:

- JUCE `WavAudioFormat` and `AudioFormatWriter` were searched as future product-reader/writer references.
- This slice uses Python standard-library `wave`, `hashlib`, and `json` outside app runtime to avoid adding a product dependency before source loading exists.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `AudioBuffer`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`, `AudioFormatWriter`, `WavAudioFormat`, `fixture`, `manifest`

Dependency/license status:

- No runtime dependency added.
- Python standard library is used as a developer/test tool only.
- `libsndfile` is listed as usable off-callback in the shared index, but was not added because this slice only generates simple PCM WAV fixtures.
- JUCE audio writer APIs were not added to the product target.

Allowed callback operations:

- None. Fixture generation is not callback-reachable.

Forbidden callback operations:

- All fixture generation, file I/O, manifest hashing, sidecar writing, WAV writing, JSON parsing, XML/YAML sidecar work, and filesystem scans.

Preparation required outside callback:

- Run `scripts/generate_test_fixtures.sh` before tests that need generated fixtures.
- Keep generated binaries in ignored `tests/fixtures/generated/`.
- Keep tracked manifest docs stable and deterministic.

Tests and guardrails:

- `scripts/generate_test_fixtures.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Inspect `docs/fixtures/generated-fixture-manifest.json`.
- Inspect `docs/fixtures/generated-fixture-behavior.md`.
- Confirm generated fixture binaries remain ignored by Git.

Real-time risk:

- `low`

Last audited:

- 2026-06-13

Notes:

- Current generator creates 47 fixtures totaling about 236 KB under the ignored generated fixture tree.
- The manifest verifies SHA-256 hashes and WAV metadata.
- The generator performs an in-process stability check by generating a second temporary fixture set and comparing manifests.

## AUD-011: 1:1 Prepared-Source Playback Router

Purpose:

- Tracks callback-reachable 1:1 routing from an already-prepared source to output channels 1 through 32.
- This is the bounded router only; it is not UI file loading or a proven file-backed playback handoff.

Status:

- `active`

Files:

- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `Source/rt/PlaybackEngine.h`
- `Source/rt/PlaybackEngine.cpp`
- `tests/rt/PlaybackEngineOneToOneTest.cpp`
- `tests/ui/PlaybackWorkflowStateMachineTest.cpp`
- `WaveRelay.jucer`
- `Builds/MacOSX/Wave Relay.xcodeproj/project.pbxproj`
- `docs/rt/adr/0008-bounded-one-to-one-playback-router.md`
- `docs/rt/adr/0014-prepared-memory-source-handoff-audit.md`
- `docs/rt/adr/0015-runtime-decoded-memory-source-connection.md`
- `docs/testing/gate7-prepared-source-handoff-audit.md`
- `docs/testing/gate8-runtime-playback-connection-artifacts.md`
- `docs/rt/adr/0017-explicit-output-mode-ui.md`
- `docs/rt/adr/0018-playback-progress-and-flexible-channel-token-import.md`
- `docs/testing/gate10-gate11-output-mode-ui-artifacts.md`
- `docs/testing/playback-ux-fix-artifacts.md`

Callback reachable:

- yes

Callback entry points:

- `WaveRelayAudioComponent::getNextAudioBlock`
- `PlaybackEngine::renderOneToOne`

Thread ownership:

- UI/background thread: owns source validation, source preparation, decoded memory-source lifetime, active output count updates, explicit output-mode selection, stopped source install, quiesced source handoff, play/pause/stop commands, seek/progress UI display, and quiesced seek/reset.
- Audio thread: owns bounded clearing, at-least-one-output capacity checks, atomic play-intent/status/progress reads/writes, source pull from the already-prepared source, and partial first-31-channel 1:1 output copies for matching active outputs.
- Background thread: decodes source PCM into memory before UI-thread install.

Reuse decision:

- `JUCE PositionableAudioSource + AudioBuffer with bounded custom channel copy; U3/U4-approved user playback source must be juce::MemoryAudioSource; transport uses atomic play/status/progress and quiesced MemoryAudioSource seek/reset; output-mode UI reuses existing PlaybackEngine one-to-one/mono branches`

JUCE classes or patterns:

- `juce::PositionableAudioSource`
- `juce::MemoryAudioSource`
- `juce::AudioBuffer<float>`
- `juce::Button`
- `juce::Slider`
- `juce::TextButton` radio-style mode controls
- `PositionableAudioSource::setNextReadPosition`
- `PositionableAudioSource::getTotalLength`
- JUCE `AudioSource` callback lifecycle.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `AudioSource`, `PositionableAudioSource`, `MemoryAudioSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, `AudioTransportSource`, `TimeSliceThread`, `CoreAudio`, `Dante`, `BlackHole`, `Sonic Sphere`, `30.1`, `transport`, `seek`, `progress`, `ended`, `output mode`, `mono downmix`, `bit-perfect`

Dependency/license status:

- Uses the existing JUCE dependency only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No external decoder, transport, queue, FIFO, or buffering dependency added.

Allowed callback operations:

- Clear provided output channels.
- Check prepared source pointer, atomic play-request state, routed channel count, active output count, callback output channel count, and prepared scratch capacity.
- Publish fixed atomic callback status and next-read-position progress.
- Pull from an already-prepared `juce::PositionableAudioSource`; for user-file playback, this must be the U3/U4-approved decoded `juce::MemoryAudioSource`.
- Copy at most source channels 1 through 32 to matching output channels.
- Leave channels above the routed 1:1 width silent.

Forbidden callback operations:

- File I/O.
- Reader construction or destruction.
- Source validation.
- Playback preparation.
- Source pointer changes.
- Non-atomic start/stop changes.
- Seek changes.
- UI progress formatting.
- Active output count updates.
- Scratch buffer resize.
- UI calls.
- Device enumeration or reconfiguration.
- Locks, logging, parser work, networking, and blocking waits.

Preparation required outside callback:

- Validate source metadata.
- Create and own the prepared source.
- For user-file playback, decode into memory and construct `juce::MemoryAudioSource` outside the callback.
- Prepare the source and playback engine for the expected block size/sample rate.
- Configure source channel count and active output count.
- Configure explicit output mode and playback-truth status outside the callback.
- Install the source stopped; apply play/pause outside the callback through atomic intent.
- Apply stop-reset and seek while the callback is detached.
- Poll progress atomics from the UI timer; drag-to-seek must pause auto-follow until the quiesced seek is committed.
- Quiesce the callback before source replacement, source destruction, reset, or seek position changes.
- Callback detach/release/reprepare during seek or output-device changes must preserve prepared source pointer, position, output mode, active-output facts, and play intent unless the graph enters a true blocked state.
- Keep direct file-backed source classes out of `PlaybackEngine`.

Tests and guardrails:

- `tests/rt/PlaybackEngineOneToOneTest.cpp`
- `tests/rt/PlaybackEngineHeadlessAcceptanceTest.cpp`
- `tests/rt/PlaybackEngineHardeningTest.cpp`
- `tests/ui/PlaybackWorkflowStateMachineTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`
- `tests/ui/PlaybackStatusModelTest.cpp`

Manual verification:

- Optional BlackHole/DVS capture only after a suitable output device path exists.
- Do not treat local meter movement or routed sample tests as physical Sonic Sphere proof.

Real-time risk:

- `medium`

Last audited:

- 2026-06-14

Notes:

- The app can install a stopped decoded `MemoryAudioSource`; Play starts callback pulls, Pause stops pulls while preserving read position, and Stop stops plus resets to sample 0.
- The app exposes `1:1 discrete` and `Mono downmix` mode controls. `1:1 discrete` remains the default and reports blocked/not-bit-perfect when active outputs are insufficient. `Mono downmix` is monitor-only and not bit-perfect.
- Playback progress is visible through fixed atomics; source end publishes `ended` status and clears play intent.
- U3/U4 accept decoded `MemoryAudioSource` only for user-file callback playback, with source replacement/seek/reset/destruction gated by a quiesced callback.
- `AudioFormatReaderSource`, `BufferingAudioSource`, and `AudioTransportSource` are rejected for direct user-file callback playback because the audited implementations include file reads and/or callback locks.
- `PlaybackWorkflowStateMachineTest` now fixture-proves the decoded-memory open/play/pause/play/stop/play/seek workflow for single WAV, interleaved 32-channel WAV, and multi-mono 32-channel folder sources, including partial 1:1 playback on available outputs, explicit mono monitor mode, paused seek, playing seek, ended restart, and replacement-stopped behavior.

## AUD-012: Mono Monitor Playback Mode

Purpose:

- Tracks callback-reachable mono monitor playback from all readable prepared-source channels to output channel 1.

Status:

- `active`

Files:

- `Source/rt/PlaybackEngine.h`
- `Source/rt/PlaybackEngine.cpp`
- `Source/WaveRelayAudioComponent.cpp`
- `tests/rt/PlaybackEngineMonoDownmixTest.cpp`
- `tests/rt/PlaybackEngineHeadlessAcceptanceTest.cpp`
- `docs/rt/adr/0010-bounded-mono-monitor-playback-mode.md`
- `docs/rt/adr/0014-prepared-memory-source-handoff-audit.md`
- `docs/rt/adr/0015-runtime-decoded-memory-source-connection.md`
- `docs/rt/adr/0016-quiesced-memory-source-transport-controls.md`
- `docs/rt/adr/0017-explicit-output-mode-ui.md`
- `docs/rt/adr/0018-playback-progress-and-flexible-channel-token-import.md`
- `docs/testing/gate8-runtime-transport-controls-artifacts.md`
- `docs/testing/gate10-gate11-output-mode-ui-artifacts.md`
- `docs/testing/playback-ux-fix-artifacts.md`
- `scripts/run_tests.sh`
- `tests/ui/PlaybackWorkflowStateMachineTest.cpp`

Callback reachable:

- yes

Callback entry points:

- `WaveRelayAudioComponent::getNextAudioBlock`
- `PlaybackEngine::renderOneToOne`
- `PlaybackEngine::renderMonoDownmixFromScratch`

Thread ownership:

- UI/background thread: owns source validation, source preparation, decoded source lifetime, active output count updates, explicit output-mode UI updates, stopped source install, play/pause/stop commands, seek/progress UI display, and quiesced seek/reset.
- Audio thread: owns bounded clearing, capacity checks, atomic play-intent/status/progress reads/writes, source pull from the already-prepared source, and deterministic mono summing into output channel 1.
- Background thread: decodes source PCM into memory before UI-thread install.

Reuse decision:

- `JUCE PositionableAudioSource + AudioBuffer with bounded deterministic mono sum; U3/U4-approved user playback source must be juce::MemoryAudioSource; transport uses atomic play/status/progress and quiesced MemoryAudioSource seek/reset; output-mode UI explicitly marks mono as monitor-only and not bit-perfect`

JUCE classes or patterns:

- `juce::PositionableAudioSource`
- `juce::MemoryAudioSource`
- `juce::AudioBuffer<float>`
- `juce::TextButton` radio-style mode controls
- `PositionableAudioSource::setNextReadPosition`
- `PositionableAudioSource::getTotalLength`
- JUCE `AudioSource` callback lifecycle.
- `juce::FloatVectorOperations` and `juce::SmoothedValue` were searched but not used because this slice requires neither vector gain nor smoothed volume.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `AudioBuffer`, `FloatVectorOperations`, `Decibels`, `SRC`, `CoreAudio`, `mono downmix`, `gain`, `routing`, `output mode`, `bit-perfect`, `stereo downmix`, `transport progress`, `ended`

Dependency/license status:

- Uses the existing JUCE dependency only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No external DSP, matrix, SRC, routing, or bass-management dependency added.

Allowed callback operations:

- Clear provided output channels.
- Check prepared source pointer, atomic play-request state, routed output count, active output count, callback output channel count, and prepared scratch capacity.
- Publish fixed atomic callback status and next-read-position progress.
- Pull from an already-prepared `juce::PositionableAudioSource`; for user-file playback, this must be the U3/U4-approved decoded `juce::MemoryAudioSource`.
- Sum finite readable prepared-source scratch channels to output channel 1.
- Leave every output channel other than output channel 1 silent.
- Publish existing bounded meter stats after rendering.

Forbidden callback operations:

- File I/O.
- Reader construction or destruction.
- Source validation.
- Playback preparation.
- Output-mode changes.
- Non-atomic start/stop changes.
- Seek changes.
- UI progress formatting.
- Active output count updates.
- Scratch buffer resize.
- Hidden normalization.
- Stereo downmix output.
- Bass management.
- UI calls.
- Device enumeration or reconfiguration.
- Locks, logging, parser work, networking, and blocking waits.

Preparation required outside callback:

- Validate source metadata.
- Create and own the prepared source.
- For user-file playback, decode into memory and construct `juce::MemoryAudioSource` outside the callback.
- Prepare the source and playback engine for the expected block size/sample rate.
- Configure source channel count, active output count, and output mode.
- Format mono monitor, partial 1:1, and blocked-output truth status outside the callback.
- Install the source stopped; apply play/pause outside the callback through atomic intent.
- Apply stop-reset and seek outside the callback with quiesced pointer/position mutation.
- Poll progress atomics from the UI timer; drag-to-seek must pause auto-follow until the quiesced seek is committed.

Tests and guardrails:

- `tests/rt/PlaybackEngineMonoDownmixTest.cpp`
- `tests/rt/PlaybackEngineHeadlessAcceptanceTest.cpp`
- `tests/rt/PlaybackEngineOneToOneTest.cpp`
- `tests/rt/PlaybackEngineHardeningTest.cpp`
- `tests/ui/PlaybackStatusModelTest.cpp`
- `tests/ui/MeterDisplayModelTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Headless acceptance renders the mono monitor path into memory buffers and verifies channel 1 output, channel 2 silence, above-31-channel contribution, non-finite silencing, insufficient-output blocking, and meter publication without requiring a listener or Core Audio hardware.
- Built-in output/headphones mono monitor can now be selected explicitly from the Playback Truth panel for local audition only.
- Do not treat local mono playback or local meter movement as physical Sonic Sphere proof.

Real-time risk:

- `medium`

Last audited:

- 2026-06-14

Notes:

- Mono monitor playback is intentionally not bit-perfect.
- Mono monitor output is an unnormalized deterministic sum to output channel 1 only.
- Channels above CH031 are included when readable in prepared-source scratch.
- The app currently exposes no user-facing output-mode switch and configures no prepared user source, so the visible app remains silent.

## AUD-013: Master Volume And Playback Truth Status

Purpose:

- Tracks callback-reachable smoothed master gain and UI-side bit-perfect/SRC/status truth.

Status:

- `active`

Files:

- `Source/rt/PlaybackEngine.h`
- `Source/rt/PlaybackEngine.cpp`
- `Source/ui/PlaybackStatusModel.h`
- `Source/ui/PlaybackStatusModel.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `tests/rt/PlaybackEngineVolumeTest.cpp`
- `tests/ui/PlaybackStatusModelTest.cpp`
- `docs/rt/adr/0011-juce-smoothed-master-gain-and-truth-status.md`
- `scripts/run_tests.sh`

Callback reachable:

- yes for smoothed scalar gain only
- no for status computation and string formatting

Callback entry points:

- `WaveRelayAudioComponent::getNextAudioBlock`
- `PlaybackEngine::renderOneToOne`
- `PlaybackEngine::applyMasterGainToRenderedOutputs`

Thread ownership:

- UI thread: owns the master-volume slider, stores the master-gain target through `PlaybackEngine::setMasterGainOutsideCallback`, and formats playback truth status.
- Audio thread: owns JUCE `SmoothedValue` state and applies bounded scalar gain to already-rendered output samples.
- Background thread: no runtime worker exists yet.

Reuse decision:

- `JUCE SmoothedValue plus UI-side status model; no dedicated SRC engine`

JUCE classes or patterns:

- `juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>`
- JUCE `AudioSource` callback lifecycle.
- `juce::Decibels`, `AudioProcessorValueTreeState`, `SliderAttachment`, `ButtonAttachment`, and `applyGainRamp` were searched but not used in this app-shaped slice.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `SmoothedValue`, `Decibels`, `SRC`, `resampler`, `r8brain`, `libsamplerate`, `SpeexDSP`, `applyGainRamp`

Dependency/license status:

- Uses the existing JUCE dependency only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No external SRC, resampler, DSP, or parameter-attachment dependency added.

Allowed callback operations:

- Load the atomic master-gain target.
- Advance JUCE `SmoothedValue`.
- Apply the same scalar gain to already-rendered output samples for the current routed width.
- Continue publishing existing bounded meter stats after gain is applied.

Forbidden callback operations:

- UI reads.
- Slider reads.
- Status computation.
- Status string formatting.
- SRC creation or reconfiguration.
- File I/O.
- Reader construction or destruction.
- Source validation.
- Playback preparation.
- Output-mode changes.
- Start/stop changes.
- Seek changes.
- Active output count updates.
- Scratch buffer resize.
- Locks, logging, parser work, networking, and blocking waits.

Preparation required outside callback:

- Store master-gain target from UI/background code only.
- Compute bit-perfect/SRC/playback status outside the callback.
- Treat SRC as status-only until a future JUCE SRC path or external SRC dependency has its own ADR and approval.

Tests and guardrails:

- `tests/rt/PlaybackEngineVolumeTest.cpp`
- `tests/ui/PlaybackStatusModelTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Launch the app and confirm the master-volume slider and playback truth label update clearly.
- Do not treat bit-perfect status as available until a source is prepared.

Real-time risk:

- `medium`

Last audited:

- 2026-06-14

Notes:

- Bit-perfect is true only for prepared, 1:1, native-rate, unity-volume playback with no active SRC.
- Mono monitor mode, non-unity volume, and SRC ON are always not bit-perfect.
- No custom SRC exists.
- Sample-rate mismatch can be reported as `SRC ON` only when an approved SRC path is marked available/active by non-realtime state.

## AUD-014: Read-Only Metadata Sidecar Display

Purpose:

- Tracks JSON/XML/YAML sidecar parsing and display-only title, artist, album, album-art reference, channel-label, and metadata status.

Status:

- `active`

Files:

- `Source/ui/MetadataSidecar.h`
- `Source/ui/MetadataSidecar.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `tests/ui/MetadataSidecarTest.cpp`
- `docs/rt/adr/0012-read-only-sidecar-metadata-display.md`
- `scripts/run_tests.sh`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: formats prepared sidecar status and displays title/artist/album/art placeholder metadata warnings.
- Audio thread: no metadata ownership and no callback access.
- Background thread: discovers and parses selected-source sidecars during source preparation, performs album-art path checks, and publishes read-only metadata in the preparation snapshot. Future image decode remains assigned to this lane before it becomes broad user-facing work.

Reuse decision:

- `JUCE JSON/XML plus bounded display-only flat YAML reader; no external parser dependency`

JUCE classes or patterns:

- `juce::JSON`
- `juce::var`
- `juce::XmlDocument`
- `juce::File`
- UI-side display-model split established by `DeviceStatusModel`, `MeterDisplayModel`, and `PlaybackStatusModel`.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JSON`, `XML`, `YAML`, `metadata`, `libsndfile`, `bEXT`, `iXML`, `JUCE JSON`, `XmlDocument`, `var`

Dependency/license status:

- Uses the existing JUCE dependency only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No YAML, JSON, XML, image, metadata, or artwork dependency added.

Allowed callback operations:

- none for this surface

Forbidden callback operations:

- Sidecar discovery.
- File reads.
- Filesystem path checks.
- JSON parsing.
- XML parsing.
- YAML parsing.
- Image decode.
- Metadata lookup.
- Channel-label formatting.
- Warning formatting.
- Routing mutation from metadata.
- Locks, logging, parser work, networking, and blocking waits.

Preparation required outside callback:

- Source selection.
- Sidecar discovery.
- Parse and validation.
- Album-art path resolution.
- Display summary formatting.
- Channel-label formatting.
- Any future image loading/decoding.

Tests and guardrails:

- `tests/ui/MetadataSidecarTest.cpp`
- `tests/ui/PlaybackPreparationTest.cpp`
- Album parsing coverage for JSON, XML, and YAML sidecars.
- Preparation snapshot coverage proving selected-source metadata is discovered on the background preparation path.
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Launch the app and confirm the metadata status area and left-rail current-track summary are visible after source preparation and do not imply sidecars affect routing.
- Confirm selected JSON/XML/YAML sidecars show warnings without changing 1:1 routing.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- JSON and XML use JUCE parsers.
- YAML support is deliberately limited to flat display-only `key: value` sidecars.
- Unknown fields are tolerated and counted.
- Album art is a path reference only; missing art displays a placeholder warning.
- Channel labels are display-only and do not mutate `PlaybackPreparation` or `PlaybackEngine`.
- Album is display-only metadata and does not affect source validation, routing, or transport.

## AUD-015: Single-Window Status, Warning, And Meter UI Composition

Purpose:

- Tracks the production-utility shell with a fixed left transport rail and right tabbed workspace for Files / Queue, Meters, Settings, and Diagnostics.

Status:

- `active`

Files:

- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `Source/ui/SourceValidation.h`
- `Source/ui/SourceValidation.cpp`
- `Source/ui/DeviceStatusModel.h`
- `Source/ui/DeviceStatusModel.cpp`
- `Source/ui/MeterDisplayModel.h`
- `Source/ui/MeterDisplayModel.cpp`
- `Source/ui/PlaybackStatusModel.h`
- `Source/ui/PlaybackStatusModel.cpp`
- `tests/ui/DeviceStatusModelTest.cpp`
- `tests/ui/SourceValidationTest.cpp`
- `tests/ui/MeterDisplayModelTest.cpp`
- `tests/ui/PlaybackStatusModelTest.cpp`
- `docs/ui/figma-prototype-brief.md`
- `docs/testing/wave-relay-objective-audio-test-gate-plan.md`

Callback reachable:

- no

Callback entry points:

- none for UI composition
- `WaveRelayAudioComponent::getNextAudioBlock` remains the only app callback entry point and was not changed for this surface

Thread ownership:

- UI thread: owns JUCE component layout, left transport rail, album-art placeholder, current-track summary, tabbed workspace, labels, grouped panels, source-open buttons, async file/folder choosers, prepared-metadata display, source warning aggregation, slider interaction, and timer-driven meter display updates.
- Audio thread: owns only callback rendering and fixed meter publication already tracked in earlier entries.
- Background thread: selected-source validation, decoded-memory preparation, sidecar discovery/parsing, album-art path checks, and stale-result suppression run through the existing request-id preparation coordinator.

Reuse decision:

- `JUCE Component/Label/GroupComponent/TabbedComponent/TextButton/FileChooser/Slider/Timer plus existing UI display models; no new UI framework, meter widget dependency, production fader bank, or callback-state polling path`

JUCE classes or patterns:

- `juce::Component`
- `juce::Label`
- `juce::GroupComponent`
- `juce::TabbedComponent`
- `juce::TextButton`
- `juce::FileChooser`
- `juce::Slider`
- `juce::Timer`
- `juce::AudioDeviceManager`

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `Component`, `TextButton`, `FileChooser`, `Timer`, `SliderAttachment`, `AudioDeviceManager`, `meter`, `VU`, `PPM`, `Dante`, `DVS`, `CoreAudio`

Dependency/license status:

- Uses the existing JUCE dependency only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No Figma runtime dependency, UI framework, meter widget library, Dante dependency, or CoreAudio backend abstraction added.

Allowed callback operations:

- none for UI composition

Forbidden callback operations:

- UI layout.
- UI drawing.
- Label text updates.
- File chooser launch/result handling.
- Warning aggregation.
- Timer callbacks.
- Device enumeration.
- String formatting.
- Status model computation.
- Meter dB formatting.
- Locks, allocation, logging, file I/O, parser work, networking, and blocking waits.

Preparation required outside callback:

- Gather current device display facts.
- Launch file/folder choosers and update selected-source display facts on the UI thread.
- Receive display-only sidecar metadata from the background preparation snapshot and summarize it for the current source.
- Format playback truth status.
- Format sidecar metadata status.
- Aggregate warning text.
- Poll meter snapshots from the UI thread at display cadence.

Tests and guardrails:

- `tests/ui/DeviceStatusModelTest.cpp`
- `tests/ui/SourceValidationTest.cpp`
- `tests/ui/MeterDisplayModelTest.cpp`
- `tests/ui/PlaybackStatusModelTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Launch the app and confirm the left transport rail remains visible across Files / Queue, Meters, Settings, and Diagnostics tabs.
- Confirm the left rail shows album-art placeholder, current title/artist/album summary, transport controls, seek, volume, output mode, bit-perfect truth, device status, warning summary, and compact meter summary.
- Confirm the Files / Queue tab shows source-open actions, current source status, and a current-item queue summary.
- Confirm the Settings tab shows output device selection and full playback truth details.
- Confirm the Meters tab appears immediately after Files / Queue, shows the full meter row with sparse odd-number source labels, constrains the meter strip to a capped height/aspect ratio, vertically centers the meter block in the panel, and keeps the bottom proof note to `RMS source activity, not hardware proof`.
- Confirm the Diagnostics tab shows warnings, validation report, and metadata detail.
- Do not treat local meter or device visibility as Dante/Sonic Sphere physical output proof.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This surface is display, source-selection, and source-truth composition only.
- It does not add per-channel faders, proof/capture automation, or metadata-driven routing.
- Meter polling remains UI-side and reads the existing latest-value snapshot.
- The full meter row is placed on its own tab and uses a layout-only height/aspect cap, vertically centered in the panel, so taller windows do not stretch the bars into a tall, skinny shape.
- Source-open actions use the existing prepared-memory source handoff path; this GUI revision does not change callback rendering or source lifetime policy.

## AUD-016: CSV Validation Report Diagnostics

Purpose:

- Tracks Phase 14 CSV-first diagnostics built from non-realtime source, device, playback, metadata, and proof-lane snapshots.

Status:

- `active`

Files:

- `Source/ui/ValidationReport.h`
- `Source/ui/ValidationReport.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `tests/ui/ValidationReportTest.cpp`
- `docs/testing/validation-report-schema.md`
- `docs/testing/validation-report-sample.csv`
- `scripts/run_tests.sh`

Callback reachable:

- no

Callback entry points:

- none for report generation
- `WaveRelayAudioComponent::getNextAudioBlock` remains unchanged for this surface

Thread ownership:

- UI thread: builds current report snapshots from already-collected UI-side state and copies CSV text to the clipboard when requested.
- Audio thread: no report ownership and no report-generation calls.
- Background thread: no worker exists yet; future file-save/export can run outside the callback.

Reuse decision:

- `Existing SourceValidation, DeviceStatusModel, PlaybackStatusModel, MetadataSidecar, and proof-lane docs plus standard CSV escaping; no PDF/report framework, no callback synchronization, and no hardware-proof inference`

JUCE classes or patterns:

- Existing JUCE app/UI component command for user-triggered clipboard export.
- `juce::SystemClipboard` for UI-side copy command.
- `juce::FileChooser` and file writing were searched but intentionally not used in `WaveRelayAudioComponent` because that file is callback-adjacent and guarded against file/UI dialog patterns.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `metadata`, `Dante`, `CoreAudio`, `CSV`, `FileChooser`, `FileOutputStream`, `text output`

Dependency/license status:

- Uses the existing JUCE dependency only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No CSV, PDF, spreadsheet, report, Dante, CoreAudio utility, or external metadata dependency added.

Allowed callback operations:

- none for report generation

Forbidden callback operations:

- Report snapshot construction.
- CSV escaping.
- String formatting.
- Clipboard export.
- File writing.
- File save dialogs.
- Device enumeration.
- Source validation.
- Sidecar parsing.
- Playback status computation.
- Locks, allocation, logging, parser work, networking, and blocking waits.

Preparation required outside callback:

- Validate source facts before report generation.
- Gather device facts and device summary.
- Compute playback truth/SRC/bit-perfect status.
- Parse sidecar metadata for display only.
- Build proof-lane and warning strings from non-realtime state.

Tests and guardrails:

- `tests/ui/ValidationReportTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Launch the app and press `Copy CSV report`.
- Paste the clipboard into a text editor and confirm the first row starts with `schema_version,snapshot_source`.
- Confirm the CSV says `non-realtime snapshot`.
- Confirm it does not contain `Speaker-proven` unless a future hardware gate has explicit evidence.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- The current UI command exports the current no-source app state to clipboard because user source selection is not implemented yet.
- File-save export is intentionally deferred to a future non-callback-adjacent UI component.
- This report is diagnostic evidence only; it does not mutate playback state or device routing.

## AUD-017: Local Multichannel Qualification Evidence

Purpose:

- Tracks Phase 15 local qualification evidence for headless mono monitor, 31-channel 1:1 identity, 32+ channel ignore behavior, inactive-channel silence, device availability notes, and proof-lane labels before any Dante/Sonic Sphere production claim.

Status:

- `active`

Files:

- `scripts/run_local_qualification.sh`
- `docs/testing/local-multichannel-qualification.md`
- `docs/testing/local-qualification-artifacts/local-multichannel-qualification-report.md`
- `docs/testing/local-qualification-artifacts/local-multichannel-qualification-summary.csv`
- `docs/testing/local-qualification-artifacts/coreaudio-device-snapshot.txt`

Callback reachable:

- no

Callback entry points:

- none for qualification reporting
- Existing `PlaybackEngine` callback behavior remains covered by headless render tests.

Thread ownership:

- Script/offline test process: runs full headless tests, fixture verification, realtime guardrail, and optional Core Audio device snapshot collection through `system_profiler`.
- UI thread: no new ownership.
- Audio thread: no new ownership.
- Background thread: no app worker exists for qualification.

Reuse decision:

- `Existing headless PlaybackEngine tests, fixture generator, realtime guardrail, JUCE/Core Audio device visibility patterns, and optional BlackHole runtime-device evidence; no capture engine, CoreAudio backend abstraction, Dante integration, or speaker-proof inference`

JUCE classes or patterns:

- Existing `PlaybackEngine` headless render tests use JUCE `PositionableAudioSource` and `AudioBuffer`.
- Existing device status pattern uses JUCE `AudioDeviceManager`, `AudioIODevice`, and `AudioIODeviceType` outside the callback.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `BlackHole`, `CoreAudio`, `Dante`, `DVS`, `Sonic Sphere`, `30.1`, `AudioDeviceManager`, `AudioIODevice`, `capture`

Dependency/license status:

- Uses existing JUCE dependency and Apple/macOS runtime tools only. JUCE remains AGPLv3/commercial under the existing project dependency.
- BlackHole is an optional GPL-3.0 runtime virtual driver for local testing only; no BlackHole code is vendored or linked.
- DVS and Dante Controller remain commercial/manual-review runtime tools and are not used or vendored by this gate.

Allowed callback operations:

- none for qualification reporting

Forbidden callback operations:

- Device snapshot collection.
- Capture file I/O.
- Test logging.
- Route discovery.
- Qualification label computation.
- Core Audio/JUCE device enumeration.
- Dante/DVS inspection.
- UI calls, locks, allocation, parser work, networking, and blocking waits.

Preparation required outside callback:

- Run headless render tests.
- Run fixture verification.
- Run realtime guardrail.
- Collect Core Audio device snapshot when available.
- Attach human built-in/headphone mono-monitor evidence before claiming `Local-ready`.
- Attach BlackHole 32/64 or equivalent capture evidence before claiming `Multichannel-ready`.
- Run separate DVS/Dante Controller and physical/capture gates before any Dante or speaker proof claim.

Tests and guardrails:

- `scripts/run_local_qualification.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Run `scripts/run_local_qualification.sh`.
- Open the generated report and confirm the headless/unit, fixture, and guardrail lines pass.
- Confirm BlackHole and DVS availability notes are explicit.
- Confirm `Local-ready`, `Multichannel-ready`, Dante routing, and speaker proof remain `not claimed` unless the required external evidence is attached.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This gate records exact unavailable-device notes when BlackHole or DVS are not present.
- BlackHole visibility is not enough for `Multichannel-ready`; virtual-device capture must prove channel identity and inactive-channel silence.
- DVS visibility is not Dante routing proof, and neither local meters nor virtual-device capture are physical speaker proof.

## AUD-018: Manual Dante/Sonic Sphere Production Gate

Purpose:

- Tracks Phase 16 production evidence boundaries for `Dante-ready` and `Speaker-proven` claims.
- Separates automated preflight evidence from Dante Controller routing proof, channel identity proof, physical/capture proof, and soak evidence.

Status:

- `active`

Files:

- `scripts/run_production_preflight.sh`
- `docs/testing/dante-sonic-sphere-production-gate.md`
- `docs/testing/production-gate-artifacts/production-preflight-report.md`
- `docs/testing/production-gate-artifacts/production-preflight-summary.csv`
- `docs/testing/production-gate-artifacts/production-result-template.md`
- `docs/testing/production-gate-artifacts/coreaudio-production-device-snapshot.txt`

Callback reachable:

- no

Callback entry points:

- none for production preflight or manual evidence capture

Thread ownership:

- Script/offline test process: runs local qualification, Debug build, Release build, fixture verification, realtime guardrail, and Core Audio device snapshot collection.
- Human/manual session: owns Dante Controller route export, wired-network confirmation, channel-walk observation, physical/capture proof, and soak result.
- UI thread: no new ownership.
- Audio thread: no new ownership.
- Background thread: no app worker exists for production-gate evidence.

Reuse decision:

- `Manual runbook and preflight evidence packet using existing local qualification, build scripts, guardrails, and Core Audio visibility snapshots; no automated local proof of physical speaker output, Dante routing automation, capture engine, Dante SDK dependency, or callback evidence capture`

JUCE classes or patterns:

- No new JUCE runtime classes.
- Existing device visibility remains the JUCE `AudioDeviceManager`/`AudioIODevice` pattern outside the callback.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `Dante Virtual Soundcard`, `DVS`, `Dante Controller`, `CoreAudio`, `Sonic Sphere`, `30.1`, `BlackHole`

Dependency/license status:

- Uses existing JUCE dependency and Apple/macOS runtime tools only. JUCE remains AGPLv3/commercial under the existing project dependency.
- Dante Virtual Soundcard and Dante Controller are commercial/manual-review runtime tools and are not vendored or automated by this gate.
- BlackHole remains an optional GPL-3.0 runtime virtual driver for local testing only and is not vendored or linked.

Allowed callback operations:

- none for production-gate evidence

Forbidden callback operations:

- Dante Controller route export.
- Device snapshot collection.
- Production evidence capture.
- Channel-walk logging.
- Soak logging.
- Network/Dante inspection.
- File I/O.
- UI calls, locks, allocation, parser work, networking, and blocking waits.

Preparation required outside callback:

- Run production preflight.
- Confirm wired gigabit Dante network.
- Start and configure DVS or Dante/Core Audio device before launching Wave Relay.
- Export Dante Controller routes/subscriptions and clock-domain evidence.
- Verify Wave Relay device output count.
- Perform channel-walk identity proof.
- Perform physical speaker or trusted capture proof.
- Run at least a 30-minute soak at production buffer size.

Tests and guardrails:

- `scripts/run_production_preflight.sh`
- `scripts/run_local_qualification.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Fill out `docs/testing/production-gate-artifacts/production-result-template.md`.
- Attach the Dante Controller route export.
- Attach channel-walk observation or trusted capture evidence for CH001 through CH030 plus LFE/CH031.
- Attach the 30-minute soak result.
- Choose exactly one label whose required evidence is present.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- The preflight report always keeps `Dante-ready`, `Dante-routed`, and `Speaker-proven` as `not claimed`.
- `Dante-ready` requires DVS/Core Audio visibility plus Dante Controller route and clock evidence.
- `Speaker-proven` requires physical speaker or trusted capture channel identity proof and a successful soak.

## AUD-019: Release Candidate Hardening Evidence

Purpose:

- Tracks Phase 17 release-candidate hardening evidence without adding product features.
- Aggregates full-suite, fixture, guardrail, build, callback timing, invalid-input, production-preflight, proof-lane, and known-limitation evidence.

Status:

- `active`

Files:

- `tests/rt/PlaybackEngineHardeningTest.cpp`
- `scripts/run_release_candidate_hardening.sh`
- `docs/testing/release-candidate-hardening.md`
- `docs/testing/release-candidate-artifacts/release-candidate-hardening-report.md`
- `docs/testing/release-candidate-artifacts/release-candidate-summary.csv`

Callback reachable:

- no new app callback code
- yes, test coverage exercises existing `PlaybackEngine::renderOneToOne` callback-reachable behavior in memory

Callback entry points:

- Existing `WaveRelayAudioComponent::getNextAudioBlock`
- Existing `PlaybackEngine::renderOneToOne`

Thread ownership:

- Script/offline test process: runs production preflight and generates release-candidate evidence artifacts.
- Test process: runs the bounded `PlaybackEngineHardeningTest` render loop over preallocated buffers.
- UI thread: no new ownership.
- Audio thread: no new runtime ownership.
- Background thread: no app worker exists for release-candidate evidence.

Reuse decision:

- `Existing production preflight, local qualification, run_tests harness, fixture generator, realtime guardrail, Xcode build scripts, PlaybackEngine headless patterns, and registry/thread-map audits; no new product feature, transport, capture engine, device-selection flow, custom timing framework, or dependency`

JUCE classes or patterns:

- Existing JUCE `PositionableAudioSource` and `AudioBuffer` headless test pattern.
- Existing JUCE app/build/test harness.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `PlaybackEngine`, `renderOneToOne`, `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `SRC`, `memory`, `soak`

Dependency/license status:

- Uses existing JUCE dependency and Apple/macOS runtime tools only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No new runtime, test, timing, memory, soak, capture, SRC, Dante, or reporting dependency added.

Allowed callback operations:

- Existing bounded `PlaybackEngine` render operations only.

Forbidden callback operations:

- Allocation.
- Locks.
- File I/O.
- Logging.
- UI calls.
- Device enumeration.
- Report generation.
- Timing instrumentation.
- Memory inspection.
- Soak logging.
- Parser work.
- Networking.
- Blocking waits.

Preparation required outside callback:

- Compile and run full test suite.
- Run fixture verification.
- Run realtime guardrail.
- Run Debug and Release builds.
- Generate production preflight artifacts.
- Generate release-candidate hardening report.
- Attach UI smoke, local monitor, virtual-device, Dante, and speaker evidence only when those manual gates actually run.

Tests and guardrails:

- `tests/rt/PlaybackEngineHardeningTest.cpp`
- `scripts/run_release_candidate_hardening.sh`
- `scripts/run_production_preflight.sh`
- `scripts/run_local_qualification.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Run `scripts/run_release_candidate_hardening.sh`.
- Open the generated report and confirm the public release label is `not assigned`.
- Confirm stronger labels are not claimed without matching external evidence.
- Perform UI smoke, local monitor, BlackHole capture, DVS/Dante, or Sonic Sphere tests separately before promoting proof lanes.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- `PlaybackEngineHardeningTest` reports average render time and resident-memory observations for existing in-memory prepared-source paths.
- The hardening report still does not assign `Local-ready`; device selection is now UI-visible, but local monitor evidence, expanded proof evidence, and release-label requirements remain separate.
- Long-duration local app soak remains manual/unavailable until runtime playback exists.

## AUD-020: Basic Release Gate Audit Evidence

Purpose:

- Tracks the offline audit that maps section 13 basic release gates to current evidence lanes and explicit blockers.
- Prevents headless, unit, fixture, device-visibility, Dante-visibility, and physical speaker proof from being collapsed into a stronger release label.

Status:

- `active`

Files:

- `scripts/run_release_gate_audit.sh`
- `docs/testing/basic-release-gate-audit.md`
- `docs/testing/release-gate-artifacts/basic-release-gate-audit.md`
- `docs/testing/release-gate-artifacts/basic-release-gate-summary.csv`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- Script/offline process: runs release-candidate hardening and writes the basic release-gate matrix.
- UI thread: no new ownership.
- Audio thread: no new ownership.
- Background thread: no app worker exists for this audit surface.

Reuse decision:

- `Existing release-candidate hardening, production preflight, local qualification, validation diagnostics, source-validation tests, PlaybackEngine tests, meter tests, status-model tests, registry entries, and thread-map ownership notes; no capture engine, release-label assignment, custom SRC, custom transport, custom device backend, or dependency`

JUCE classes or patterns:

- Existing JUCE `PositionableAudioSource`, `AudioBuffer`, `SmoothedValue`, `AudioFormatManager`, `AudioFormatReader`, `AudioSourcePlayer`, and callback lifecycle patterns are referenced as evidence sources only.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `AudioTransportSource`, `BufferingAudioSource`, `SmoothedValue`, `AudioBuffer`, `SRC`, `bit-perfect`, `soak`, `release`

Dependency/license status:

- Uses existing JUCE dependency and Apple/macOS tools only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No new runtime, test, capture, SRC, Dante, report-generation, or device dependency added.

Allowed callback operations:

- None from this audit surface.

Forbidden callback operations:

- Allocation.
- Locks.
- File I/O.
- Logging.
- UI calls.
- Device enumeration.
- Report generation.
- Parser work.
- Networking.
- Timing instrumentation.
- Memory inspection.
- Soak logging.
- Blocking waits.

Preparation required outside callback:

- Run release-candidate hardening.
- Generate the basic release-gate matrix.
- Attach human local monitor, virtual-device capture, Dante route, or physical speaker evidence only when those gates actually run.

Tests and guardrails:

- `scripts/run_release_gate_audit.sh`
- `scripts/run_release_candidate_hardening.sh`
- `scripts/run_production_preflight.sh`
- `scripts/run_local_qualification.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Run `scripts/run_release_gate_audit.sh`.
- Open the generated audit report and confirm public release label remains unassigned.
- Confirm blocked gates are not promoted without a matching artifact.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This audit still blocks a basic user playback release until the current runtime playback flow has updated local monitor evidence, expanded metadata tray evidence, virtual-device capture, Dante route proof, and Sonic Sphere physical proof.
- This is an evidence-boundary result, not a callback-safety failure.

## AUD-021: Risk And Mitigation Audit Evidence

Purpose:

- Tracks the offline audit that maps section 15 risks to current mitigations, evidence, and stop conditions.
- Keeps risk-control claims separate from runtime release readiness and physical speaker proof.

Status:

- `active`

Files:

- `scripts/run_risk_mitigation_audit.sh`
- `docs/testing/risk-mitigation-audit.md`
- `docs/testing/risk-mitigation-artifacts/risk-mitigation-audit.md`
- `docs/testing/risk-mitigation-artifacts/risk-mitigation-summary.csv`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- Script/offline process: runs the basic release-gate audit and writes the risk-control matrix.
- UI thread: no new ownership.
- Audio thread: no new ownership.
- Background thread: no app worker exists for this audit surface.

Reuse decision:

- `Existing risk list, release-gate audit, release-candidate hardening, production preflight, local qualification, realtime guardrail, registry entries, thread-map ownership, ADRs, validation diagnostics, playback tests, meter tests, metadata tests, and status tests; no runtime behavior, playback feature, proof-lane weakening, dependency, custom SRC, custom transport, custom CoreAudio backend, Dante automation, capture engine, or release-label assignment`

JUCE classes or patterns:

- Existing JUCE `PositionableAudioSource`, `AudioBuffer`, `SmoothedValue`, `AudioFormatManager`, `AudioFormatReader`, `AudioSourcePlayer`, and callback lifecycle patterns are referenced as evidence sources only.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `AudioTransportSource`, `BufferingAudioSource`, `SmoothedValue`, `AudioBuffer`, `SRC`, `bit-perfect`, `sidecar`, `metadata`, `parser`, `dependency`, `speaker proof`, `release`

Dependency/license status:

- Uses existing JUCE dependency and Apple/macOS tools only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No new runtime, test, parser, capture, SRC, Dante, report-generation, or device dependency added.

Allowed callback operations:

- None from this audit surface.

Forbidden callback operations:

- Allocation.
- Locks.
- File I/O.
- Logging.
- UI calls.
- Device enumeration.
- Report generation.
- Parser work.
- Networking.
- Timing instrumentation.
- Memory inspection.
- Soak logging.
- Blocking waits.

Preparation required outside callback:

- Run the basic release-gate audit.
- Generate the risk-control matrix.
- Attach human local monitor, virtual-device capture, Dante route, or physical speaker evidence only when those gates actually run.

Tests and guardrails:

- `scripts/run_risk_mitigation_audit.sh`
- `scripts/run_release_gate_audit.sh`
- `scripts/run_release_candidate_hardening.sh`
- `scripts/run_production_preflight.sh`
- `scripts/run_local_qualification.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Run `scripts/run_risk_mitigation_audit.sh`.
- Open the generated audit report and confirm public release label remains unassigned.
- Confirm every risk has a concrete mitigation, evidence source, and stop condition.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This audit currently finds risk controls active and documented, while release readiness remains blocked by missing user playback workflow, UI/device proof, virtual capture, Dante route proof, and Sonic Sphere physical proof.
- This is an evidence-boundary result, not a callback-safety failure.

## AUD-022: Codex Execution Rules Audit Evidence

Purpose:

- Tracks the offline audit that maps section 16 Codex execution rules to current evidence and future stop conditions.
- Closes the work-package trail without implying runtime release readiness or permission to skip future milestone gates.

Status:

- `active`

Files:

- `scripts/run_codex_execution_rules_audit.sh`
- `docs/testing/codex-execution-rules-audit.md`
- `docs/testing/codex-execution-artifacts/codex-execution-rules-audit.md`
- `docs/testing/codex-execution-artifacts/codex-execution-rules-summary.csv`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- Script/offline process: runs the risk-and-mitigation audit and writes the execution-rules matrix.
- UI thread: no new ownership.
- Audio thread: no new ownership.
- Background thread: no app worker exists for this audit surface.

Reuse decision:

- `Existing AGENTS.md policy, work-package execution rules, risk-and-mitigation audit, release-gate audit, release-candidate hardening, production preflight, local qualification, realtime guardrail, registry entries, thread map, ADRs, first setup verification, build scripts, and test scripts; no runtime behavior, product feature, weakened stop condition, release-label assignment, dependency, custom SRC, custom transport, custom CoreAudio backend, Dante automation, or capture engine`

JUCE classes or patterns:

- Existing JUCE `PositionableAudioSource`, `AudioBuffer`, `SmoothedValue`, `AudioFormatManager`, `AudioFormatReader`, `AudioSourcePlayer`, and callback lifecycle patterns are referenced as evidence sources only.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `AudioTransportSource`, `BufferingAudioSource`, `SmoothedValue`, `AudioBuffer`, `SRC`, `bit-perfect`, `sidecar`, `metadata`, `parser`, `dependency`, `speaker proof`, `release`, `audit`, `execution`

Dependency/license status:

- Uses existing JUCE dependency and Apple/macOS tools only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No new runtime, test, parser, capture, SRC, Dante, report-generation, process, or device dependency added.

Allowed callback operations:

- None from this audit surface.

Forbidden callback operations:

- Allocation.
- Locks.
- File I/O.
- Logging.
- UI calls.
- Device enumeration.
- Report generation.
- Parser work.
- Networking.
- Timing instrumentation.
- Memory inspection.
- Soak logging.
- Blocking waits.

Preparation required outside callback:

- Run the risk-and-mitigation audit.
- Generate the execution-rules matrix.
- Keep future product and proof work blocked until explicit future milestones add their own Reuse Decisions, tests, registry entries, and audits.

Tests and guardrails:

- `scripts/run_codex_execution_rules_audit.sh`
- `scripts/run_risk_mitigation_audit.sh`
- `scripts/run_release_gate_audit.sh`
- `scripts/run_release_candidate_hardening.sh`
- `scripts/run_production_preflight.sh`
- `scripts/run_local_qualification.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

Manual verification:

- Run `scripts/run_codex_execution_rules_audit.sh`.
- Open the generated audit report and confirm every execution rule has a concrete evidence path.
- Confirm public release label remains unassigned.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This audit closes the current 20-slice work package trail, but it does not implement user playback, device selection, output-mode UI, virtual-device capture, Dante route proof, or Sonic Sphere physical proof.
- Future audio work must still begin with a fresh Reuse Decision and cannot inherit this audit as permission to skip runtime proof.

## AUD-023: User Playback Feature Batch Work Package

Purpose:

- Tracks the planning package for the basic-release feature batch: UI file/folder open, runtime user-file playback, transport controls, output-mode UI, device-selection UI, expanded metadata tray, album-art display, and local/virtual proof evidence.
- Device-selection UI is now implemented by `AUD-008`; remaining package work still needs separate milestone evidence where not yet implemented.

Status:

- `active`

Files:

- `docs/work-packages/wave-relay-user-playback-feature-batch.md`
- `docs/rt/audio_surface_registry.md`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- Documentation/planning process: defines future UI, preparation/background, audio-thread, and proof-evidence ownership.
- UI thread: no new runtime ownership in this slice.
- Audio thread: no new runtime ownership in this slice.
- Background thread: no new runtime ownership in this slice.

Reuse decision:

- `Existing SourceValidation, PlaybackPreparation, PlaybackEngine, DeviceStatusModel, PlaybackStatusModel, MetadataSidecar, MeterDisplayModel, validation-report, qualification, release-gate, risk, and execution-rule audit patterns; future implementation must use JUCE source/device primitives first and remain blocked until milestone-specific Reuse Decisions, registry updates, thread-map updates, objective gate artifacts, tests, and callback-safety audits are complete`

JUCE classes or patterns:

- Future package milestones are directed to evaluate `AudioFormatManager`, `AudioFormatReader`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `FileChooser`, `AudioDeviceManager`, `AudioDeviceSelectorComponent`, `AudioIODevice`, `PositionableAudioSource`, `Timer`, and JUCE image-loading patterns.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `AudioBuffer`, `FloatVectorOperations`, `SmoothedValue`, `SRC`, `resampler`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `Sonic Sphere`, `metadata`, `JSON`, `XML`, `YAML`

Dependency/license status:

- Documentation-only slice. No new runtime, parser, SRC, CoreAudio, Dante, capture, image, telemetry, or report dependency added.
- Future package milestones must keep dependency/license review in the same task before any new dependency is introduced.

Allowed callback operations:

- None from this planning surface.

Forbidden callback operations:

- Allocation.
- Locks.
- File I/O.
- Logging.
- UI calls.
- Device enumeration or reconfiguration.
- Reader, source, transport, buffering, or resampler construction/destruction.
- Parser work.
- Image decode.
- Status formatting.
- Report generation.
- Networking.
- Blocking waits.

Preparation required outside callback:

- Future milestones must prepare source validation, folder scans, sidecar discovery, album-art path checks, image decoding, reader/source creation, buffering/transport setup, seek/reset work, output-mode changes, active-output updates, device selection/reconfiguration, and proof report generation outside the callback.

Tests and guardrails:

- This planning slice requires `scripts/check_rt_audio.sh`, `scripts/build_debug_macos.sh`, and `git diff --check`.
- Future runtime milestones require the package-specific tests listed in `docs/work-packages/wave-relay-user-playback-feature-batch.md`.
- Future runtime milestones must also produce the matching artifacts from `docs/testing/wave-relay-objective-audio-test-gate-plan.md`.

Manual verification:

- Confirm the package does not claim local/virtual proof, Dante proof, or Sonic Sphere physical proof.
- Confirm the suggested next task is Milestone U1 only.
- Confirm U1 does not add broad folder scanning before U2 background/cancel ownership.
- Confirm U4 cannot start until U3 accepts the exact source handoff for callback use.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This entry does not unblock product audio by itself.
- User playback, device selection, output-mode UI, expanded metadata tray, local monitor proof, virtual-device capture, Dante route proof, and Sonic Sphere physical proof still require future implementation milestones.
- The package hard-gates broad user-facing folder validation behind background/cancel ownership.
- The package hard-gates runtime user-file playback behind exact source-handoff evidence for zero callback file I/O, locks/waits, allocation/free, and lifetime races.

## AUD-024: Playback State Graph UI/Background Contract

Purpose:

- Tracks the canonical playback state graph as the current UI/background contract for playback state, source lifecycle, transport intent, output-mode policy, playlist/navigation intent, seek behavior, status labels, warning labels, and proof labels.
- Records that the graph governs UI/background state and display policy only; it is not callback behavior.

Status:

- `active`

Files:

- `Source/ui/PlaybackStatusModel.h`
- `Source/ui/PlaybackStatusModel.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `Source/rt/PlaybackEngine.h`
- `Source/rt/PlaybackEngine.cpp`
- `docs/rt/playback_state_graph.md`
- `docs/rt/playback_state_machine_graph.md`
- `docs/rt/playback_state_graph_contract.yaml`
- `docs/rt/adr/0019-playback-state-graph-contract.md`
- `docs/rt/codex_workflow.md`
- `AGENTS.md`
- `scripts/check_playback_state_graph_contract.py`
- `scripts/check_rt_audio.sh`
- `scripts/run_tests.sh`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: `PlaybackStatusModel` exposes graph-state policy helpers using the existing contract vocabulary, and `WaveRelayAudioComponent` uses those helpers before Play, source preparation completion, output-mode changes, device changes, seek, stop, and display updates.
- Background thread: future source validation, decode/preparation, playlist/m3u parsing, stale-request handling, warning formatting, and proof-label assembly must conform to the contract.
- Audio thread: no graph ownership. The callback remains governed by `PlaybackEngine`, atomics, and the realtime contract.

Reuse decision:

- `existing-project-pattern`

JUCE classes or patterns:

- Existing `PlaybackPreparation`, `PlaybackStatusModel`, `PlaybackEngine` outside-callback setters, request-id preparation, quiesced seek/reset, and JUCE callback lifecycle patterns remain the preferred implementation boundaries.
- `PlaybackEngine::setActiveOutputChannelsOutsideCallback` updates current output-capacity facts from the UI side while the callback is quiesced.
- JUCE `AudioTransportSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, and `TimeSliceThread` remain references only unless a later callback reachability audit and ADR accepts them.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `AudioTransportSource`, `AudioFormatReaderSource`, `AudioFormatManager`, `BufferingAudioSource`, `TimeSliceThread`, `PositionableAudioSource`, `MemoryAudioSource`, `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`, `SPSC`, `seqlock`, `lock-free`, `latest value`, `VU`, `PPM`, `LUFS`, `R128`, `BS.1770`, `true peak`, `dBTP`, `SRC`, `resampler`, `FFT`, `spatial`, `VBAP`, `DBAP`, `MBAP`, `SOFA`, `HRTF`, `CoreAudio`

Dependency/license status:

- No runtime dependency added.
- Existing JUCE dependency/license status is unchanged.

Allowed callback operations:

- None from this graph contract. The callback may only continue using already-existing `PlaybackEngine` render/status atomics and bounded source pulls.

Forbidden callback operations:

- Parser work for playlist, m3u, JSON, XML, YAML, sidecars, metadata, images, or filenames.
- File I/O, folder scans, reader construction, source construction/destruction, source reset, source seek, SRC setup, device enumeration, warning formatting, UI calls, logging, allocation, locks, waits, thread joins, networking, and report generation.

Preparation required outside callback:

- Source selection, validation, playlist/m3u parsing, metadata and sidecar work, decode/preparation, request cancellation, stale completion handling, source replacement, seek/reset, output-mode selection, warning/status/proof label formatting, and graph compliance checks.

Tests and guardrails:

- `scripts/check_playback_state_graph_contract.py`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `tests/ui/PlaybackStatusModelTest.cpp`
- `tests/rt/PlaybackEngineOneToOneTest.cpp`
- `tests/ui/PlaybackWorkflowStateMachineTest.cpp`

Manual verification:

- Confirm future playback state work includes a Playback State Graph Compliance Note.
- Confirm future graph deviations update Markdown, YAML, tests, registry, and a superseding ADR when significant.
- Confirm no future implementation treats the graph as permission to add callback parser, decoder, transport, SRC, source lifetime, or warning-formatting behavior.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This entry records adoption of the existing graph by current UI/background transport policy; it does not add a new transport, decoder, SRC path, or callback parser.
- ADR 0019 accepts this graph as the playback/source/output UI state contract.
- `docs/rt/playback_state_graph.md` is the canonical human-readable graph. `docs/rt/playback_state_machine_graph.md` is retained as a compatibility reference.
- The YAML contract is intentionally compact so guardrails can detect drift without requiring a new YAML dependency.
- `PlaybackWorkflowStateMachineTest` exercises the graph policy through the existing decoded-memory runtime handoff and prints transition traces for play/pause/resume/stop/replay/seek, multichannel partial 1:1, explicit mono monitor mode, replacement, device changes, and SRC-unavailable states. The trace is test-process output only, not callback logging.

## AUD-025: User Workflow Smoke And Responsiveness Evidence

Purpose:

- Tracks Milestone U9 evidence for the current single-window user workflow: open, validate, prepare, play, pause, stop, seek, output-mode switch, device-policy handling, metadata display, warning visibility, unsupported-source failure, and Gate 13 UI/audio-boundary expectations.
- Records the human-observed JSON-sidecar playback smoke pass from the Debug app and the automated state-machine coverage that makes invalid preparation non-playable.

Status:

- `active`

Files:

- `docs/testing/user-workflow-smoke.md`
- `tests/ui/PlaybackWorkflowStateMachineTest.cpp`
- `docs/work-packages/wave-relay-user-playback-feature-batch.md`
- `docs/rt/audio_surface_registry.md`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: owns manual file/folder selection, source-open state display, transport button intent, output-mode button intent, metadata visibility, warnings, meter text, and report/copy controls.
- Background thread: existing preparation helpers own source validation, file decode, folder validation, and decoded-memory handoff before the UI installs a prepared source.
- Audio thread: no new ownership. Existing `PlaybackEngine` render/status paths remain the only callback-reachable playback behavior.

Reuse decision:

- `Existing project patterns were reused: PlaybackWorkflowStateMachineTest, PlaybackPreparation, PlaybackStatusModel, PlaybackEngine, MetadataSidecar, ValidationReport, MeterDisplayModel, generated fixtures, human-test-files, Gate 13 artifact docs, and registry entries. JUCE MemoryAudioSource and AudioBuffer remain sufficient for the headless workflow proof. No new source player, transport, decoder, folder scanner, device backend, report system, or callback telemetry was introduced.`

JUCE classes or patterns:

- Existing `juce::MemoryAudioSource`, `juce::AudioBuffer`, `juce::File`, `PositionableAudioSource`-compatible source handoff, and callback lifecycle boundaries.
- Existing UI-side `Timer` polling and model-snapshot display patterns remain the intended GUI path; this slice does not add a new timer.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `JUCE`, `Timer`, `MemoryAudioSource`, `AudioBuffer`, `PositionableAudioSource`, `AudioTransportSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, `TimeSliceThread`, `SmoothedValue`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `metadata`, `JSON`, `XML`, `YAML`, `CSV`

Dependency/license status:

- No dependency added.
- Existing JUCE dependency/license status is unchanged.

Allowed callback operations:

- None from this evidence surface. The callback may only continue bounded rendering through existing `PlaybackEngine` paths.

Forbidden callback operations:

- UI smoke, report copy/export, warning formatting, metadata display, sidecar parsing, folder validation, file I/O, image decode, source preparation, source replacement, device selection, output-mode changes, seeking, logging, allocation, locks, waits, networking, and test trace output.

Preparation required outside callback:

- Manual source selection, source validation, sidecar parsing, decoded-memory creation, metadata/artwork facts, warning labels, report generation, transport intent, seek/reset, output-mode selection, and device-policy changes.

Tests and guardrails:

- `tests/ui/PlaybackWorkflowStateMachineTest.cpp` now covers unsupported single-file failure, mismatched multi-mono failure, rejected Play from `InvalidSource`, rejected seek from `InvalidSource`, and no playback intent for invalid sources.
- `docs/testing/user-workflow-smoke.md` records the repeatable manual smoke checklist, human-observed JSON-sidecar pass, Gate 13 boundary note, and remaining manual proof.
- Required verification: `scripts/run_tests.sh`, `scripts/generate_test_fixtures.sh --verify-only`, `scripts/check_rt_audio.sh`, `git diff --check`, Debug build, and Release build.

Manual verification:

- Human smoke passed for JSON-sidecar single WAV on Debug build `debug-20260615191943`: preparation completed, metadata appeared, playback reached `Ended`, bit-perfect status stayed visible, and stereo-output warning stayed visible.
- Device-menu switching and report copy/export still need human passes if the current GUI exposes those controls.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This entry does not claim Local-ready, Virtual-device-proven, Dante-visible, Dante-routed, or Speaker-proven evidence.
- U10 remains responsible for local monitor and virtual capture evidence.

## AUD-026: Local Qualification And Proof-Lane Evidence

Purpose:

- Tracks Milestone U10 evidence generation for local monitor and virtual-device qualification lanes after the user workflow smoke exists.
- Keeps headless render proof, user-workflow smoke, Core Audio device visibility, local monitor proof, virtual-device capture, Dante route proof, and physical speaker proof as separate labels.

Status:

- `active`

Files:

- `scripts/run_local_qualification.sh`
- `scripts/record_local_monitor_proof.sh`
- `scripts/run_release_candidate_hardening.sh`
- `scripts/run_release_gate_audit.sh`
- `docs/testing/local-multichannel-qualification.md`
- `docs/testing/local-monitor-proof.md`
- `docs/testing/local-qualification-artifacts/local-multichannel-qualification-report.md`
- `docs/testing/local-qualification-artifacts/local-multichannel-qualification-summary.csv`
- `docs/testing/local-qualification-artifacts/coreaudio-device-snapshot.txt`
- `docs/testing/release-gate-artifacts/basic-release-gate-audit.md`
- `docs/testing/release-gate-artifacts/basic-release-gate-summary.csv`
- `docs/rt/audio_surface_registry.md`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: owns the human-operated local playback workflow used for manual mono-monitor evidence.
- Background thread: existing source preparation remains responsible for source validation/decode before playback.
- Audio thread: no new ownership. The callback remains limited to existing `PlaybackEngine` render and meter-publication paths.
- External tools: local qualification scripts run outside the app process and generate docs/CSV/device snapshots only.

Reuse decision:

- `Existing qualification scripts, release-gate audit scripts, generated fixtures, PlaybackEngine headless tests, PlaybackWorkflowStateMachineTest, user-workflow smoke artifact, and Core Audio system_profiler snapshots were reused. No capture engine, custom CoreAudio backend, Dante automation, route parser, transport, decoder, SRC, or physical-proof inference was introduced.`

JUCE classes or patterns:

- Existing JUCE-backed app and tests only: `AudioBuffer`, `MemoryAudioSource`, `PositionableAudioSource`-compatible prepared source path, `SmoothedValue`, and JUCE callback lifecycle.

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `BlackHole`, `CoreAudio`, `Dante`, `DVS`, `Sonic Sphere`, `30.1`, `AudioBuffer`, `MemoryAudioSource`, `PositionableAudioSource`, `SmoothedValue`, `SRC`, `resampler`, `speaker proof`, `capture`

Dependency/license status:

- No dependency added.
- `system_profiler` is a macOS system tool used outside the app process for a device snapshot when available.
- BlackHole, DVS, Dante Controller, and Sonic Sphere remain external runtime/manual proof tools and are not vendored or automated by this slice.

Allowed callback operations:

- None from this evidence surface.

Forbidden callback operations:

- Device snapshots, local qualification report generation, release-gate audit generation, capture orchestration, route parsing, Dante inspection, physical speaker proof inference, file I/O, logging, UI calls, allocation, locks, waits, networking, and test trace output.

Preparation required outside callback:

- Human local-monitor evidence, Core Audio device snapshot capture, virtual-device capture, channel identity stats, release-gate classification, and all report/CSV generation.

Tests and guardrails:

- `scripts/run_local_qualification.sh`
- `scripts/run_release_gate_audit.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `git diff --check`

Manual verification:

- U9 user-workflow smoke is present and referenced by local qualification.
- Human-reported local mono-monitor evidence is present in `docs/testing/local-monitor-proof.md`.
- `scripts/record_local_monitor_proof.sh` now provides the exact local-monitor evidence capture path.
- Local-ready is not assigned as a public release label until the evidence includes exact output device, active app build, source file, output mode, expected audible result, and observed result.
- Virtual-device-proven is not claimed until BlackHole 32/64 or equivalent capture proves CH001-CH030 plus LFE/CH031 identity and inactive-channel silence.
- Dante-ready, Dante-routed, and Speaker-proven remain unclaimed without Dante Controller route export and physical/trusted capture proof.

Real-time risk:

- `low`

Last audited:

- 2026-06-15

Notes:

- This evidence slice updates generated qualification/audit wording to match the current user-facing playback workflow.
- It does not add runtime audio behavior or a capture engine.
- Complete local monitor evidence is captured by a shell script outside the app process and remains separate from virtual, Dante, and speaker proof lanes.

## AUD-027: Orbisonic Source-Lane Telemetry

Purpose:

- Tracks the Wave Relay-owned Orbisonic telemetry provider that publishes CH001-CH030 source-lane meter snapshots for later Orbital View Turbo consumption.
- Keeps source-lane origin meters separate from speaker/output truth, Dante proof, and physical Sonic Sphere proof.

Status:

- `active`

Files:

- `Source/ui/MeterOutputSettings.h`
- `Source/ui/MeterOutputSettings.cpp`
- `Source/ui/OrbisonicSourceLaneTelemetry.h`
- `Source/ui/OrbisonicSourceLaneTelemetry.cpp`
- `Source/WaveRelayAudioComponent.h`
- `Source/WaveRelayAudioComponent.cpp`
- `tests/ui/MeterOutputSettingsTest.cpp`
- `tests/ui/OrbisonicSourceLaneTelemetryTest.cpp`
- `docs/rt/adr/0022-orbisonic-source-lane-telemetry.md`
- `scripts/run_tests.sh`
- `WaveRelay.jucer`

Callback reachable:

- no

Callback entry points:

- none

Thread ownership:

- UI thread: owns the Settings-tab `Meter Outputs` controls, JUCE app-property persistence, timer-side meter snapshot reads, source-lane frame mapping, registry JSON writes, POSIX shared-memory setup, and shared-memory frame publication.
- Audio thread: no new ownership. The callback remains limited to existing `PlaybackEngine` render and `MeterHandoff` publication.
- Background thread: no new ownership.

Reuse decision:

- `Existing Wave Relay MeterHandoff snapshots, UI Timer polling, JUCE ApplicationProperties/ComboBox/Label patterns, and the documented Orbisonic telemetry POSIX shared-memory/registry ABI were reused. No Swift package import, custom metering algorithm, VU/PPM/LUFS/true-peak analyzer, transport, decoder, SRC, ring buffer, lock-free queue, or callback telemetry path was introduced.`

JUCE classes or patterns:

- `juce::ApplicationProperties`
- `juce::PropertiesFile`
- `juce::ComboBox`
- `juce::Label`
- existing `juce::Timer` polling path

External libraries:

- none

Local library index entries searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- Search terms: `sourceLaneMeters`, `speakerMeters`, `ProcessLocalLatestSlot`, `shared-memory`, `SPSC`, `seqlock`, `latest value`, `VU`, `PPM`, `LUFS`, `R128`, `BS.1770`, `true peak`, `dBTP`, `BallisticsFilter`

Dependency/license status:

- No external dependency added.
- Uses macOS system POSIX shared-memory APIs outside the audio callback.
- Uses the documented Orbisonic telemetry ABI as an interoperability contract; no Swift package code is vendored or linked into Wave Relay.

Allowed callback operations:

- None from this telemetry surface.

Forbidden callback operations:

- Registry JSON reads/writes, shared-memory create/open/map/unmap/unlink, shared-memory frame publication, settings persistence, filesystem access, JSON formatting, logging, allocation, locks, waits, networking, SwiftUI, and consumer notification.

Preparation required outside callback:

- Load persisted meter-output settings.
- Create/register the Orbisonic provider segment.
- Read timer-polled meter snapshots.
- Map CH001-CH030 into source lane IDs 1-30.
- Publish source-lane latest frames and heartbeat registry records.

Tests and guardrails:

- `tests/ui/MeterOutputSettingsTest.cpp`
- `tests/ui/OrbisonicSourceLaneTelemetryTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`

Manual verification:

- Launch the app, open Settings, and confirm `Meter Outputs` shows `Source lane meters` for app meter reads and Orbisonic telemetry publication.
- Confirm Orbisonic registry records appear under `~/Library/Caches/Orbisonic/Telemetry/registry-v1/providers/` while Wave Relay is running.
- Do not expect current Orbital View Turbo live rendering to display this source-lane slot until a later Turbo consumer update adds `sourceLaneMeters` support.

Real-time risk:

- `low`

Last audited:

- 2026-06-17

Notes:

- The provider publishes exactly 30 source-lane records for CH001-CH030.
- LFE/source channel 31 and unused channel 32 are not published.
- RMS/peak/clip values come from existing Wave Relay meter snapshots. No new ballistics or loudness calculation was added.
- Source-lane telemetry explains origin, not destination, and is not Dante route proof or physical speaker proof.
