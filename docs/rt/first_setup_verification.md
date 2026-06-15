# First Setup Verification

Date: 2026-06-13

Project root:

- `/Users/jeremyguillory/Documents/vibecode-projects/Wave Relay JUCE`

Inspection result:

- `.jucer`: `WaveRelay.jucer`.
- Xcode workspace/project under `Builds/MacOSX`: `Builds/MacOSX/Wave Relay.xcodeproj`.
- Source tree: `Source/Main.cpp`, `Source/WaveRelayAudioComponent.*`, `Source/rt/AudioKernel.*`, `Source/rt/README.md`, and `Source/ui/README.md`.
- Callback entry points found: `prepareToPlay`, `getNextAudioBlock`, and `releaseResources` in `Source/WaveRelayAudioComponent.cpp`.
- Existing runtime implementation: JUCE GUI application with a silence-only audio callback and realtime kernel.
- Git repository: present at `/Users/jeremyguillory/Documents/vibecode-projects/Wave Relay JUCE`.
- Verified Projucer app path: `/Users/jeremyguillory/Documents/vibecode-JUCE/Projucer.app`.
- Shared realtime index: readable at `/Users/jeremyguillory/Documents/vibecode-projects/All-projects-assets/research reports/realtime-audio-code-library-index.md`.

Commands run:

```sh
pwd
git status --short
rg --files
find . -name '*.jucer' -print
rg -n "prepareToPlay|getNextAudioBlock|releaseResources|processBlock|audioDeviceIOCallback|AudioIODeviceCallback|AudioAppComponent|AudioProcessor|AudioSource|Source/rt" .
sed -n '1,80p' docs/rt/realtime-audio-code-library-index.md
rg -n "Last updated:|Decision: use|Decision: study|Decision: manual-review|Decision: avoid|libebur128|SPSC|CoreAudio|JUCE|lock-free|VU|PPM|LUFS|R128|true peak|SRC|FFT|VBAP|DBAP|MBAP|SOFA|HRTF" "/Users/jeremyguillory/Documents/vibecode-projects/All-projects-assets/research reports/realtime-audio-code-library-index.md"
find . -iname '*fey*' -o -iname '*30.1*' -o -iname '*sonic*sphere*'
grep -Fc '<!-- BEGIN: RT_AUDIO_REUSE_AND_REGISTRY_POLICY -->' AGENTS.md
grep -Fc '<!-- END: RT_AUDIO_REUSE_AND_REGISTRY_POLICY -->' AGENTS.md
find Source -type f | sort
scripts/check_rt_audio.sh
scripts/build_debug_macos.sh
scripts/build_release_macos.sh
scripts/run_tests.sh
scripts/generate_test_fixtures.sh
git diff --check
git status --short
```

Results:

- Realtime guardrail: passed.
- Debug macOS build: passed after Phase 1 project generation.
- Release macOS build: passed after Phase 1 project generation.
- Test harness: passed the Phase 2 silence-kernel stress test.
- Fixture generator scaffold: passed as an explicit no-fixtures-yet placeholder.
- `git diff --check`: passed.
- `git status --short`: available; dirty worktree contains the intentional Phase 0 and Phase 1 scaffold changes.
- Realtime policy block in `AGENTS.md`: exactly one begin marker and one end marker.
- Separate FEY 30.1 reference file in this checkout: not found.

Setup status:

- Guardrail setup is complete.
- JUCE project skeleton and generated `Builds/MacOSX` project exist.
- Product audio beyond silence remains blocked until the relevant approved milestone.
- Build verification is available through `scripts/build_debug_macos.sh` and `scripts/build_release_macos.sh`.
- Git diff/status verification is available in this checkout.

## First Real-Time Audio Audit

Date: 2026-06-13

Scope:

- Phase 0 documentation and architecture scaffold only.
- No source-code implementation, audio callback, transport, file playback, metering, routing, device I/O, telemetry, or sidecar parser was added.

Reuse Decision:

- Feature: documentation and architecture scaffold.
- Existing project pattern searched: existing `docs/rt` files, `AGENTS.md`, setup scripts, and current `Source` tree.
- JUCE pattern searched: `AudioAppComponent`, `AudioProcessor`, `getNextAudioBlock`, `processBlock`, `prepareToPlay`, and `releaseResources`.
- Realtime library index terms searched: `JUCE`, `CoreAudio`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: keep documentation current and block implementation until the JUCE project exists.
- Rejected approaches: implementing callback, kernel, file playback, device I/O, metering, routing, SRC, telemetry, or parser code before project generation.
- License/dependency status: no dependency added.
- Callback reachability: none.
- Preparation required outside callback: all current work is documentation and guardrail verification.
- Operations forbidden in callback: no callback exists; future callback work remains governed by `docs/rt/realtime_contract.md`.
- Tests required: realtime guardrail script and build-script blocker verification.
- Audit required before next milestone: Phase 1 build/guardrail infrastructure must keep this audit current.

Audit findings:

- `.jucer`: not found.
- Generated Xcode workspace/project under `Builds/MacOSX`: not found.
- Callback implementation files: not found.
- Callback entry points in implementation source: none.
- UI implementation source: not found.
- Background worker implementation source: not found.
- `Source` contains only `Source/rt/README.md` and `Source/ui/README.md`.
- `docs/rt/audio_surface_registry.md` and `docs/rt/thread_map.md` agree that no callback, UI implementation, or background worker exists.
- `docs/rt/adr/README.md` and `docs/rt/adr/template.md` exist; no ADR was added because this audit made no architecture or dependency decision.
- Shared realtime library index is readable and contains the required decision markers.

Audit result:

- Pass for Phase 0 documentation state.
- Superseded by the Phase 1 skeleton and build-harness audit below.

## Phase 1 Skeleton And Build-Harness Audit

Date: 2026-06-13

Scope:

- Projucer-owned JUCE GUI application skeleton.
- Generated Xcode project.
- Debug and Release build scripts.
- Empty test harness and fixture generator scaffold.
- No audio callback, audio device manager, file playback, device enumeration, metering, routing, SRC, telemetry, or parser implementation.

Reuse Decision:

- Feature: JUCE project skeleton and local build/test harness.
- Existing project pattern searched: current scripts, `AGENTS.md`, `docs/rt`, Projucer instructions, and generated project output.
- JUCE pattern searched: Projucer `.jucer`, generated Xcode project, JUCE GUI app skeleton, `AudioAppComponent`, `AudioProcessor`, `prepareToPlay`, `getNextAudioBlock`, and `processBlock`.
- Realtime library index terms searched: `JUCE`, `CoreAudio`, `AudioAppComponent`, `AudioProcessor`, `prepareToPlay`, `getNextAudioBlock`, `processBlock`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: use JUCE/Projucer project generation and existing script conventions.
- Rejected approaches: hand-editing only Xcode source lists, adding product behavior during scaffolding, or adding callback code before Phase 2.
- License/dependency status: JUCE 8+ is AGPL-3.0/commercial per the shared realtime index; closed-source distribution needs a commercial JUCE license or other compliant path.
- Callback reachability: none.
- Preparation required outside callback: all current build/test/fixture setup is outside callback.
- Operations forbidden in callback: no callback exists; future callback code remains governed by `docs/rt/realtime_contract.md`.
- Tests required: Debug build, Release build, realtime guardrail, empty test harness, fixture scaffold, and callback-symbol search.
- Audit required before next milestone: Phase 2 must write a callback-specific Reuse Decision before adding callback code.

Audit findings:

- `WaveRelay.jucer` exists and is the source of truth for generated Xcode project structure.
- `Builds/MacOSX/Wave Relay.xcodeproj` exists.
- `xcodebuild -list` finds exactly one scheme: `Wave Relay - App`.
- `Source/Main.cpp` is a placeholder JUCE GUI app only.
- No callback entry points were found in `Source`, `WaveRelay.jucer`, `JuceLibraryCode`, or the generated Xcode project.
- `scripts/run_tests.sh` exits clearly with no tests implemented yet.
- `scripts/generate_test_fixtures.sh` exits clearly without generating fixtures in Phase 1.
- `Builds/MacOSX/build/` is ignored.

Audit result:

- Pass for Phase 1 skeleton and build harness.
- Superseded by the Phase 2 silence callback audit below.

## Phase 2 Silence Callback Audit

Date: 2026-06-13

Scope:

- JUCE audio callback host in `Source/WaveRelayAudioComponent.*`.
- Silence-only realtime kernel in `Source/rt/AudioKernel.*`.
- Offline silence stress test in `tests/rt/AudioKernelSilenceTest.cpp`.
- No file playback, routing, metering, device-selection UI, SRC, telemetry, sidecar parsing, folder scanning, or background worker implementation.

Reuse Decision:

- Feature: thin callback and silence kernel.
- Existing project pattern searched: Phase 1 `Source/Main.cpp`, `.jucer`, generated Xcode project, `docs/rt`, and guardrail scripts.
- JUCE pattern searched: `AudioAppComponent`, `AudioDeviceManager`, `AudioSourcePlayer`, `AudioSource`, `AudioSourceChannelInfo`, `prepareToPlay`, `getNextAudioBlock`, `releaseResources`, `AudioBuffer`, and `FloatVectorOperations`.
- Realtime library index terms searched: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio render callback constraints`, `CoreAudio / AudioUnit / HAL`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE `AudioDeviceManager` + `AudioSourcePlayer` + `AudioSource` callback lifecycle delegates to a `Source/rt` silence kernel.
- Rejected approaches: `juce_audio_utils`/`AudioAppComponent` because it pulled in unnecessary processor/plugin GUI dependencies for this slice; file playback; meters; device routing UI; logging; allocation; or UI calls from callback.
- License/dependency status: JUCE 8+ remains AGPL-3.0/commercial per the shared realtime index; added JUCE `juce_audio_basics` and `juce_audio_devices`; no external dependency added.
- Callback reachability: yes, `WaveRelayAudioComponent::getNextAudioBlock` delegates to `AudioKernel::renderSilence`.
- Preparation required outside callback: JUCE device-manager initialization, audio callback registration, and kernel preparation happen outside `getNextAudioBlock`.
- Operations forbidden in callback: allocation, locks, I/O, logging, UI, parsing, filesystem access, networking, waits, and device changes.
- Tests required: block-size/sample-rate silence stress test, guardrail scanner, Debug build, Release build, callback-symbol audit, and diff hygiene.
- Audit required before next milestone: Phase 3 must keep device facts and refresh work outside the callback.

Audit findings:

- `Source/WaveRelayAudioComponent.cpp` contains the only callback entry points.
- `getNextAudioBlock` performs a null-buffer check and delegates to `AudioKernel::renderSilence`.
- `AudioKernel::renderSilence` performs bounded channel/sample writes to zero only.
- `AudioKernel` does not allocate, lock, log, call UI, perform I/O, parse, touch the filesystem, use networking, wait, or reconfigure devices.
- The test harness covers block sizes 16, 32, 64, 128, 256, 512, 1024, and 2048 at 44.1 kHz, 48 kHz, and 96 kHz.
- Projucer resave completed cleanly into fresh stdout/stderr files.
- Debug build passed after adding the callback host and audio modules.
- Release build passed after adding the callback host and audio modules.

Audit result:

- Pass for Phase 2 silence-only callback boundary.
- Superseded by the Phase 3 device status audit below.

## Phase 3 Device Status Audit

Date: 2026-06-13

Scope:

- Display-only Core Audio output status in `Source/WaveRelayAudioComponent.*`.
- Pure UI-side device status model in `Source/ui/DeviceStatusModel.*`.
- Offline device status model test in `tests/ui/DeviceStatusModelTest.cpp`.
- No file playback, routing, metering, device selection/reconfiguration UI, SRC, telemetry, sidecar parsing, folder scanning, or background worker implementation.

Reuse Decision:

- Feature: Core Audio device enumeration and status.
- Existing project pattern searched: current generated JUCE device manager usage, Phase 2 callback boundary, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `AudioDeviceManager`, `AudioIODevice`, `AudioIODeviceType`, `ChangeListener`, Core Audio device types, `scanForDevices`, `getDeviceNames`, `getOutputChannelNames`, and `getActiveOutputChannels`.
- Realtime library index terms searched: `CoreAudio`, `CoreAudio Device Enumeration`, `Dante Virtual Soundcard`, `DVS`, `CoreAudio multichannel format negotiation`, `BlackHole`, `JUCE`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE device manager first, direct Core Audio stream-configuration check only if JUCE is insufficient for true 30/31/32-channel counts.
- Rejected approaches: custom Core Audio backend abstraction, direct device reconfiguration from the callback, callback-side device enumeration, and treating DVS/BlackHole name hints as physical output proof.
- License/dependency status: JUCE and Apple/Core Audio runtime exposure through JUCE only; DVS is a runtime commercial dependency and is not vendored; BlackHole is not vendored; no external dependency added.
- Callback reachability: no, device status code is not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Preparation required outside callback: enumerate, refresh, and validate device facts on the UI/background side before any future callback consumption.
- Operations forbidden in callback: Core Audio/JUCE device queries, `scanForDevices`, device reconfiguration, device-name scanning, UI status mutation, logging, allocation, file I/O, parsing, networking, locks, and blocking waits.
- Tests required: device model tests, guardrail scanner, Debug build, Release build, callback-symbol audit, and manual device checks.
- Audit required before next milestone: Phase 4 must keep internal test signal work bounded in `Source/rt` and must not add device-routing behavior.

Audit findings:

- `Source/WaveRelayAudioComponent.cpp` still contains the only callback entry points.
- `getNextAudioBlock` remains a null-buffer check plus `AudioKernel::renderSilence`.
- Device facts are collected by `collectDeviceStatus()` on the UI side using JUCE `AudioDeviceManager`, `AudioIODevice`, and `AudioIODeviceType`.
- Device scanning is tied to startup and JUCE device-manager change notifications, not a realtime callback path.
- `DeviceStatusModel` reports output status using "visible" counts and "hints" rather than physical Sonic Sphere proof.
- DVS and BlackHole detection is name-based only.
- Direct Core Audio stream-configuration validation is deferred until a later routing/device-validation milestone if JUCE-visible counts prove insufficient.
- Projucer resave completed cleanly after adding `Source/ui/DeviceStatusModel.*`.

Audit result:

- Pass for Phase 3 display-only device status.
- Superseded by the Phase 4 internal test-signal audit below.

## Phase 4 Internal Test Signal Audit

Date: 2026-06-13

Scope:

- Bounded 32-channel channel-walk generator in `Source/rt/InternalTestSignal.*`.
- `AudioKernel::renderChannelWalkTestSignal` test-signal entry point.
- Offline channel-walk test in `tests/rt/InternalTestSignalChannelWalkTest.cpp`.
- No file playback, user media source, production routing, metering, device selection/reconfiguration UI, SRC, telemetry, sidecar parsing, folder scanning, or background worker implementation.

Reuse Decision:

- Feature: bounded internal test tone and 32-channel channel walk.
- Existing project pattern searched: existing `AudioKernel`, `AudioKernelSilenceTest`, `Source/rt` README rules, Phase 2 callback boundary, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `dsp::Oscillator`, `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`, `AudioSource`, and `AudioSourcePlayer`.
- Realtime library index terms searched: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Sonic Sphere`, `30.1`, `Dante`, `CoreAudio render callback constraints`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: simple bounded precomputed generator over the existing kernel output-channel pointer surface.
- Rejected approaches: arbitrary synthesizer, file-backed test source, logging from callback, custom routing layer, and adding a JUCE DSP module solely for a fixed square-wave channel walk.
- License/dependency status: existing JUCE project modules only; no external dependency added; JUCE 8+ remains AGPL-3.0/commercial per the shared realtime index.
- Callback reachability: yes, if an explicit development/test gate later invokes `AudioKernel::renderChannelWalkTestSignal`; the current app callback still calls `renderSilence`.
- Preparation required outside callback: channel count, samples-per-channel schedule, amplitude, and per-channel phase increments are prepared before rendering.
- Operations forbidden in callback: allocation, vector resize, file I/O, logging, formatting, UI calls, device queries, device reconfiguration, networking, parser calls, locks, and blocking waits.
- Tests required: CH001 through CH032 activation order, exactly one active channel per sample frame, silence on inactive outputs, guardrail scanner, Debug build, Release build, callback-symbol audit, and diff hygiene.
- Audit required before next milestone: Phase 5 fixture generation must stay outside app runtime and outside the audio callback.

Audit findings:

- `Source/WaveRelayAudioComponent.cpp` still renders silence in `getNextAudioBlock`.
- `InternalTestSignal` uses fixed-size arrays and bounded scalar state.
- `InternalTestSignal::renderChannelWalk` clears the active output region, writes a square-wave value to one active channel per sample frame, and advances a bounded CH001 through CH032 schedule.
- The channel-walk test uses uneven render block sizes so channel changes cross buffer boundaries.
- No file-backed test source, synthesizer, external library, runtime device route, or UI gate was added.
- Physical Dante/Sonic Sphere acceptance remains a separate manual gate.

Audit result:

- Pass for Phase 4 internal channel-walk test-signal foundation.
- Superseded by the Phase 5 deterministic fixture audit below.

## Phase 5 Deterministic Fixture Audit

Date: 2026-06-13

Scope:

- Offline fixture generator in `scripts/generate_test_fixtures.py`.
- Shell entrypoint in `scripts/generate_test_fixtures.sh`.
- Ignored generated fixture output under `tests/fixtures/generated/`.
- Tracked manifest and expected-behavior docs under `docs/fixtures/`.
- No app runtime source loading, playback, sidecar parsing, routing, metering, device selection/reconfiguration UI, SRC, telemetry, or background worker implementation.

Reuse Decision:

- Feature: deterministic WAV and sidecar fixture generation.
- Existing project pattern searched: `scripts/`, `tests/`, the existing fixture script scaffold, `docs/rt/audio_surface_registry.md`, and the work package fixture list.
- JUCE pattern searched: `WavAudioFormat`, `AudioFormatWriter`, `AudioFormatManager`, `AudioBuffer`, and writer metadata APIs.
- Realtime library index terms searched: `AudioBuffer`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: generated fixtures outside app runtime, no product dependency, ignored binary output plus tracked manifest docs.
- Rejected approaches: embedding generated binaries without approval, generating fixtures from callback/runtime code, adding `libsndfile`, adding a custom product decoder, or adding JUCE audio writer code to the app target for this slice.
- License/dependency status: no runtime dependency added; Python standard-library `wave`, `hashlib`, and `json` are used only as developer/test tooling; `libsndfile` was not added.
- Callback reachability: none.
- Preparation required outside callback: all fixture generation, hashing, metadata validation, manifest writing, and sidecar writing.
- Operations forbidden in callback: all fixture generation, file I/O, manifest hashing, sidecar writing, WAV writing, JSON parsing, XML/YAML sidecar work, and filesystem scans.
- Tests required: deterministic rerun/stability check, manifest verification, WAV metadata validation, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.
- Audit required before next milestone: Phase 6 source loading must consume fixtures off the audio thread and must not connect file readers to playback.

Audit findings:

- The generator creates 47 fixtures under ignored `tests/fixtures/generated/`.
- Generated fixture output is about 236 KB and is not tracked by Git.
- Tracked docs are `docs/fixtures/generated-fixture-manifest.json` and `docs/fixtures/generated-fixture-behavior.md`.
- The manifest includes SHA-256 hashes, byte counts, WAV channel counts, sample counts, sample rates, and bit depths.
- The generator performs an in-process stability check by generating a second temporary fixture set and comparing manifest entries.
- Valid fixtures include mono silence, stereo amplitude, 32-channel interleaved channel walk, 33-channel warning source, clipped source, valid 32-file multi-mono, and valid JSON/YAML/XML sidecars.
- Expected-failure fixtures include mismatched sample counts, mixed bit depth, mixed sample rates, and invalid JSON sidecar.
- `scripts/run_tests.sh` now regenerates fixtures and runs a verify-only manifest check.
- No `Source/` or callback implementation was changed in this phase.

Audit result:

- Pass for Phase 5 deterministic fixture generation.

## Phase 6 Source Validation Audit

Date: 2026-06-13

Scope:

- JUCE-reader source validation in `Source/ui/SourceValidation.*`.
- Single WAV-family validation for generated mono, stereo, 32-channel, and 33-channel fixtures.
- Deterministic `CH###` multi-mono folder validation for generated fixture folders.
- `juce_audio_formats` added to the Projucer/Xcode project.
- No playback transport, read-ahead buffer, source handoff, routing, metering, sidecar parser, UI loader, or callback reader pull.

Reuse Decision:

- Feature: single WAV-family and multi-mono source validation.
- Existing project pattern searched: `Source/ui`, fixture generator, `scripts/run_tests.sh`, `docs/rt/audio_surface_registry.md`, generated fixture docs, and prior device-status model tests.
- JUCE pattern searched: `AudioFormatManager`, `AudioFormatReader`, `WavAudioFormat`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, and metadata APIs.
- Realtime library index terms searched: `JUCE`, `AudioFormatManager`, `AudioFormatReader`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`, `CoreAudio`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE `AudioFormatManager` and `AudioFormatReader` for metadata validation only.
- Rejected approaches: custom WAV parser, adding `libsndfile`, creating playback transport, creating buffering/read-ahead infrastructure, or doing file work in callback-reachable code.
- License/dependency status: `juce_audio_formats` added under the existing JUCE AGPLv3/commercial dependency. No external dependency added.
- Callback reachability: none.
- Preparation required outside callback: file open, folder scan, reader creation, source facts, deterministic ordering, and validation warning generation.
- Operations forbidden in callback: all file, reader, metadata, directory, warning-formatting, and validation work.
- Tests required: valid/invalid single and multi-mono fixtures, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.
- Audit required before next milestone: Phase 7 playback preparation must still keep reader lifetime, transport setup, buffering, and callback handoff outside callback until separately proven.

Audit findings:

- `SourceValidation` uses JUCE readers to inspect source metadata and returns value-type results.
- Single-file validation accepts generated mono, stereo, 32-channel, and 33-channel WAV fixtures.
- 33-channel single-file validation reports that future 1:1 playback would route the first 32 channels and ignore one source channel.
- Multi-mono validation requires contiguous deterministic `CH001` through `CH###` names.
- Valid 32-file multi-mono fixtures pass.
- Mismatched sample counts, mixed bit depths, mixed sample rates, and invalid WAV-like files fail gracefully.
- `scripts/run_tests.sh` now includes `SourceValidationTest.cpp` and links only the JUCE modules/frameworks needed for that standalone test.
- Projucer resave regenerated `juce_audio_formats` integration and the Xcode project.
- No source validation function is called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.

Audit result:

- Pass for Phase 6 source loading and validation with no playback connection.

## Phase 7 Playback Preparation Architecture Audit

Date: 2026-06-14

Scope:

- Prepared playback value-state in `Source/ui/PlaybackPreparation.*`.
- Future JUCE transport/source/buffering architecture decision.
- 32-channel program bus and mono downmix bus modeled explicitly.
- Seek, reset, and underrun-to-silence state transitions tested offline.
- No audible playback, callback reader pull, source handoff, routing, metering, sidecar parser, UI loader, or decoder worker implementation.

Reuse Decision:

- Feature: prepared playback and buffer/transport strategy.
- Existing project pattern searched: `Source/ui/SourceValidation.*`, `Source/rt/AudioKernel.*`, `Source/WaveRelayAudioComponent.*`, source validation tests, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `AudioFormatManager`, `AudioFormatReader`, `AudioBuffer`, and `AbstractFifo`.
- Realtime library index terms searched: `AudioTransportSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, `TimeSliceThread`, `SPSC`, `lock-free`, `AbstractFifo`, `CHOC SPSC FIFO`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: model prepared playback as UI/background-side value state and prefer future JUCE `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`.
- Rejected approaches: custom transport, custom ring buffer, custom lock-free queue, adding CHOC/rigtorp/moodycamel, callback-side file work, and callback-side transport setup.
- License/dependency status: existing JUCE dependency only; no external dependency added.
- Callback reachability: none from the new preparation layer.
- Preparation required outside callback: reader creation, reader-source ownership, transport and buffering setup, time-slice thread startup/shutdown, seek/reset application, source snapshots, and warning/result formatting.
- Operations forbidden in callback: file I/O, reader construction/destruction, transport/source setup, buffering-source setup, queue allocation, locking, blocking waits, logging, filesystem scans, and warning string mutation.
- Tests required: prepared state lifecycle, 32+ channel bus modeling, seek/reset pending state, underrun-to-silence behavior, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.
- Audit required before next milestone: Phase 8 must prove any actual callback-reachable prepared source pull and underrun behavior before playback can be enabled.

Audit findings:

- `PlaybackPreparation` consumes `SourceValidationResult` value facts and does not open files or create JUCE readers.
- Prepared state records a 32-channel program bus, mono downmix bus, future JUCE architecture choices, source channel counts, routed channels, ignored channels, seek/reset policy, and underrun-to-silence policy.
- Future playback architecture chooses JUCE `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`.
- `callbackPullApproved` is explicitly false for this phase.
- No custom transport, ring buffer, SPSC queue, or lock-free queue implementation was added.
- No `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, or `TimeSliceThread` instance is created yet.
- No playback preparation function is called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- `scripts/run_tests.sh` now includes `PlaybackPreparationTest.cpp` and links against the same JUCE modules used by source validation.

Audit result:

- Pass for Phase 7 playback preparation architecture with no playback connection.

## Phase 8 1:1 Playback Router Audit

Date: 2026-06-14

Scope:

- Callback-reachable bounded 1:1 router in `Source/rt/PlaybackEngine.*`.
- App callback delegation from `WaveRelayAudioComponent::getNextAudioBlock` to `PlaybackEngine::renderOneToOne`.
- Offline 1:1 routing tests for 32-channel and 33-channel sources.
- Output-capacity blocking, start/stop, seek, and oversized-block-to-silence tests.
- No UI file loader, no user-file source handoff, no file-backed callback playback, no meters, no sidecar parser, and no device-selection UI.

Reuse Decision:

- Feature: 1:1 playback for channels 1 through 32.
- Existing project pattern searched: Phase 7 `Source/ui/PlaybackPreparation.*`, `Source/rt/AudioKernel.*`, `Source/WaveRelayAudioComponent.*`, `tests/rt/InternalTestSignalChannelWalkTest.cpp`, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `AudioSource`, `PositionableAudioSource`, `AudioBuffer`, `AudioFormatReaderSource`, `BufferingAudioSource`, `AudioTransportSource`, and `FloatVectorOperations`.
- Realtime library index terms searched: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Dante`, `BlackHole`, `Sonic Sphere`, `30.1`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE `PositionableAudioSource` interface, JUCE preallocated `AudioBuffer<float>` scratch storage, and bounded first-32-channel 1:1 copy.
- Rejected approaches: custom decoder, hidden remap, hidden gain, file I/O in callback, callback-side source validation, callback-side reader/source construction, callback-side start/stop/seek, and unreviewed callback use of file-backed JUCE source classes.
- License/dependency status: existing JUCE dependency only; no external dependency added.
- Callback reachability: yes, `PlaybackEngine::renderOneToOne` is reached from `WaveRelayAudioComponent::getNextAudioBlock`.
- Preparation required outside callback: source validation, prepared source ownership, source preparation, active output count, start/stop, seek, and scratch allocation through `prepare`.
- Operations forbidden in callback: file open, reader creation/destruction, source validation, warning formatting, UI calls, device enumeration/reconfiguration, scratch resize, locks, logging, parser work, networking, and blocking waits.
- Tests required: 32-channel routing, 33-channel ignore behavior, insufficient-output blocking, start/stop/seek stress, oversized block silence, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.
- Audit required before next milestone: Phase 9 meters must not derive physical Sonic Sphere proof from playback state; future user-file source handoff still needs a separate audit.

Audit findings:

- `PlaybackEngine` clears all callback outputs before any playback attempt.
- `PlaybackEngine` pulls from a source only when playback is started, a prepared source exists, routed channel count is nonzero, active outputs are sufficient, actual callback outputs are sufficient, and the callback block fits the preallocated scratch buffer.
- 32-channel test sources map source channel N to output channel N.
- 33-channel test sources route only the first 32 channels and keep output channel 33 silent.
- Insufficient active output capacity blocks playback to silence and does not pull source audio.
- Stopped playback does not advance source read position.
- Seek is applied only through an outside-callback method.
- Oversized callback blocks render silence and do not resize or pull source audio.
- `AudioFormatReaderSource::getNextAudioBlock` reads from the reader, so file-backed reader-source playback remains unapproved for callback use.
- `BufferingAudioSource` and `AudioTransportSource` use internal callback locks, so they remain unapproved for this repo's user-file callback path until a later source-handoff audit.
- The app currently configures no prepared source, so the visible app remains silent.

Audit result:

- Pass for Phase 8 bounded 1:1 prepared-source router.

## Phase 9 Always-Visible Meter Audit

Date: 2026-06-14

Scope:

- Callback-reachable bounded meter handoff in `Source/rt/MeterHandoff.*`.
- `PlaybackEngine` publication of 32-channel program meter stats after 1:1 routing and silence stats for blocked/stopped paths.
- Mono downmix meter stats over readable prepared-source scratch channels, including source channels above CH032.
- UI-side `MeterDisplayModel` formatting and JUCE `Timer` polling from `WaveRelayAudioComponent`.
- No telemetry transport, VU/PPM/LUFS/true-peak ballistics, UI drawing from callback, or physical speaker proof.

Reuse Decision:

- Feature: 32-channel program meter and mono downmix meter.
- Existing project pattern searched: `PlaybackEngine`, `AudioKernel`, `InternalTestSignal`, `DeviceStatusModel`, `PlaybackPreparation`, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `AudioBuffer`, `FloatVectorOperations`, `Decibels`, and `dsp::BallisticsFilter`.
- Realtime library index terms searched: `VU`, `PPM`, `LUFS`, `R128`, `BS.1770`, `true peak`, `dBTP`, `BallisticsFilter`, `SPSC`, `seqlock`, `latest value`, and `CHOC SPSC FIFO`.
- Preferred approach: fixed latest-value atomics plus bounded peak/clip/non-finite scans in callback-reachable code; UI-side `juce::Decibels` formatting.
- Rejected approaches: LUFS/true peak, VU/PPM ballistics, custom ballistics, CHOC FIFO, seqlock, network telemetry, string formatting in callback, and UI calls from callback.
- License/dependency status: existing JUCE dependency only; no external dependency added.
- Callback reachability: yes, `MeterHandoff::publishLatest` and `publishSilence` are reached through `PlaybackEngine::renderOneToOne`.
- Preparation required outside callback: construct fixed atomics, allocate source scratch in `prepare`/`setPreparedSource`, configure prepared source channel counts, and run UI timer polling.
- Operations forbidden in callback: allocation, locks, file I/O, device enumeration, UI calls, string formatting, logging, networking, IPC, JSON parsing, telemetry setup, and loudness/true-peak analysis.
- Tests required: program-meter channel correctness, above-32 mono contribution, clip/non-finite count, silence path, UI text formatting, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.

Audit findings:

- `MeterHandoff` owns fixed atomics for 32 program channels plus mono, clip, non-finite, and sequence values.
- `PlaybackEngine` publishes silence for stopped, no-source, insufficient-output, invalid, and oversized-block paths.
- Successful render publishes program peaks from the output buffer region actually written by the callback.
- Mono downmix meter reads the prepared-source scratch buffer, so readable source channels above CH032 can affect mono meter state without routing to output channel 33.
- UI meter text is formatted only by `MeterDisplayModel` on the UI side.
- The app always creates the meter label and updates it by timer polling.
- No local meter state claims Dante subscription or physical Sonic Sphere output.

Audit result:

- Pass for Phase 9 bounded latest-value meter handoff and always-visible meter readout.

## Phase 10 Mono Downmix Playback Audit

Date: 2026-06-14

Scope:

- Callback-reachable mono monitor playback mode in `Source/rt/PlaybackEngine.*`.
- Output-mode state configured outside the callback.
- Deterministic mono sum from all readable prepared-source scratch channels into output channel 1.
- Tests for mono, stereo, 32-channel, and 33-channel prepared sources.
- No UI mode switch, no user-file source handoff, no file-backed callback playback, no SRC, no hidden normalization, no stereo downmix output, no bass management, and no physical speaker proof.

Reuse Decision:

- Feature: mono downmix playback.
- Existing project pattern searched: Phase 8 `PlaybackEngine`, Phase 9 mono meter path in `MeterHandoff`, `PlaybackPreparation`, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `AudioBuffer`, `FloatVectorOperations`, and `SmoothedValue`.
- Realtime library index terms searched: `AudioBuffer`, `FloatVectorOperations`, `Decibels`, `SRC`, `CoreAudio`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE `PositionableAudioSource` interface, JUCE preallocated `AudioBuffer<float>` scratch storage, and bounded deterministic mono sum over readable prepared-source channels.
- Rejected approaches: stereo downmix output, hidden normalization, hidden bass management, SRC, custom gain smoothing, file I/O in callback, callback-side source validation, callback-side mode changes, and callback-side source construction.
- License/dependency status: existing JUCE dependency only; no external dependency added.
- Callback reachability: yes, mono monitor rendering is reached through `PlaybackEngine::renderOneToOne` when output mode is configured outside the callback.
- Preparation required outside callback: source validation, prepared source ownership, source preparation, active output count, output mode, start/stop, seek, and scratch allocation.
- Operations forbidden in callback: allocation, locks, file I/O, source validation, warning formatting, UI calls, device enumeration/reconfiguration, output-mode changes, scratch resize, hidden normalization, stereo downmix, bass management, logging, parser work, networking, and blocking waits.
- Tests required: mono source, stereo source deterministic mono sum, 32-channel sum, above-32-channel inclusion, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.

Audit findings:

- `PlaybackEngine` defaults to 1:1 mode, preserving existing routing behavior.
- Output mode is changed only through `setOutputModeOutsideCallback`.
- Mono monitor mode requires only output channel 1 to be available.
- Mono monitor mode sums finite samples from all readable prepared-source scratch channels, including source channels above CH032.
- Output channels other than channel 1 remain silent because `PlaybackEngine` clears the callback buffer before rendering and mono mode writes only channel 1.
- Mono monitor mode is explicitly not bit-perfect.
- The visible app status mentions the 1:1 and mono monitor engines, but no UI file loader, mode switch, or user-file playback is enabled.

Audit result:

- Pass for Phase 10 bounded mono monitor playback mode.

## Phase 11 Global Volume And Playback Truth Status Audit

Date: 2026-06-14

Scope:

- Callback-reachable JUCE-smoothed master gain in `Source/rt/PlaybackEngine.*`.
- UI-owned master-volume target control in `WaveRelayAudioComponent`.
- UI-side bit-perfect/SRC/status model in `Source/ui/PlaybackStatusModel.*`.
- Tests for unity/non-unity gain, smoothing behavior, mono not-bit-perfect, SRC ON status, and SRC unavailable status.
- No custom smoothing system, no custom SRC, no external resampler, no hidden conversion, and no status string formatting from the callback.

Reuse Decision:

- Feature: volume smoothing and bit-perfect/SRC status.
- Existing project pattern searched: `PlaybackEngine`, `PlaybackStatusModel` gap, `DeviceStatusModel`, `PlaybackPreparation`, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `SmoothedValue`, `AudioProcessorValueTreeState`, `SliderAttachment`, `ButtonAttachment`, `Decibels`, and `applyGainRamp`.
- Realtime library index terms searched: `SmoothedValue`, `Decibels`, `SRC`, `resampler`, `r8brain`, `libsamplerate`, `SpeexDSP`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE `SmoothedValue` for callback scalar gain and UI-side status model for bit-perfect/SRC truth.
- Rejected approaches: custom smoothing system, custom SRC, external SRC dependency, hidden conversion, callback status formatting, callback UI reads, and blocking sample-rate mismatch solely in the status model.
- License/dependency status: existing JUCE dependency only; no external dependency added.
- Callback reachability: yes for smoothed scalar gain only; no for status computation.
- Preparation required outside callback: master-gain target handoff, source/device sample-rate facts, output mode, SRC availability/active state, and status formatting.
- Operations forbidden in callback: UI reads, slider reads, status computation, string formatting, SRC creation/reconfiguration, file I/O, source validation, output-mode changes, scratch resize, locks, logging, parser work, networking, and blocking waits.
- Tests required: unity gain preserves samples, non-unity gain smooths rather than jumps, non-unity status is not bit-perfect, mono status is not bit-perfect, SRC ON status is not bit-perfect, SRC-unavailable mismatch status is explicit, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.

Audit findings:

- `PlaybackEngine` stores the master-gain target in an atomic written outside the callback.
- The callback loads the target, advances JUCE `SmoothedValue`, applies bounded scalar gain to routed output samples, and then publishes meter stats.
- Unity target preserves output samples.
- Non-unity target ramps rather than jumping directly to the target.
- `PlaybackStatusModel` claims bit-perfect only for prepared, 1:1, native-rate, unity-volume playback with no SRC.
- Mono monitor mode, non-unity volume, SRC ON, and SRC unavailable states are all not bit-perfect.
- No dedicated custom SRC engine or external SRC dependency was added.

Audit result:

- Pass for Phase 11 JUCE-smoothed master gain and playback truth status.

## Phase 12 Metadata Sidecar Read-Only Audit

Date: 2026-06-14

Scope:

- UI-side metadata sidecar parser/display model in `Source/ui/MetadataSidecar.*`.
- Visible metadata status area in `WaveRelayAudioComponent`.
- Tests for valid JSON/XML/YAML sidecars, invalid JSON warning, unknown-field tolerance, missing sidecar, missing album-art placeholder, channel-label display, and routing non-mutation.
- No callback-reachable parser, no image decode, no metadata-driven routing, no parser dependency, and no user-file playback workflow.

Reuse Decision:

- Feature: read-only metadata and JSON/XML/YAML sidecars.
- Existing project pattern searched: `SourceValidation`, `PlaybackPreparation`, `DeviceStatusModel`, `MeterDisplayModel`, `PlaybackStatusModel`, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `juce::JSON`, `juce::var`, `juce::XmlDocument`, `juce::File`, metadata support, and XML utilities.
- Realtime library index terms searched: `JSON`, `XML`, `YAML`, `metadata`, `libsndfile`, `bEXT`, `iXML`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE JSON/XML parsing plus a bounded flat YAML display parser, all outside the callback.
- Rejected approaches: callback parsing, strict generic playback blocking on invalid sidecars, embedded/base64 artwork, image decode, sidecar-driven routing mutation, and a new parser dependency with unclear license.
- License/dependency status: existing JUCE dependency only; no external parser or image dependency added.
- Callback reachability: none.
- Preparation required outside callback: sidecar discovery, parse, album-art path resolution, display summary, channel-label display, and warning formatting.
- Operations forbidden in callback: all parsing, file reads, path checks, image decode, metadata lookup, channel-label formatting, routing mutation from metadata, UI calls, locks, logging, networking, and blocking waits.
- Tests required: valid JSON/XML/YAML sidecars, invalid sidecar warning, unknown-field tolerance, missing sidecar, missing album-art placeholder, channel-label display, routing non-mutation, realtime guardrail, Debug build, Release build, callback-symbol audit, and diff hygiene.

Audit findings:

- JSON sidecars parse through JUCE `JSON`.
- XML sidecars parse through JUCE `XmlDocument`.
- YAML support is a narrow flat `key: value` display parser and not a general configuration parser.
- Unknown fields are ignored and counted.
- Missing album-art references produce a placeholder warning and no image decode.
- Invalid sidecars warn without blocking generic playback.
- Channel labels are display-only.
- `MetadataSidecarTest` proves parsing a valid sidecar does not alter prepared 1:1 routing for a 33-channel source.
- `WaveRelayAudioComponent` displays metadata status, but no user source selection or file playback workflow exists yet.

Audit result:

- Pass for Phase 12 read-only metadata sidecar display.

## Phase 13 UI Composition Audit

Date: 2026-06-15

Scope:

- Single-window JUCE utility layout in `WaveRelayAudioComponent`.
- Always-visible output, playback, source metadata, warning, and meter panels.
- Device/playback/meter display-model tests for warning visibility, meter visibility, and 20 Hz meter polling cadence.

Audit result:

- Pass for Phase 13 UI composition. UI layout, warning aggregation, and meter label updates are UI-thread work and are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.

## Phase 14 CSV Validation Report Audit

Date: 2026-06-15

Scope:

- UI-side validation report snapshot/export model in `Source/ui/ValidationReport.*`.
- Clipboard CSV command in `WaveRelayAudioComponent`.
- Stable schema docs and sample CSV under `docs/testing/`.
- Tests for schema stability, CSV escaping, source/device/playback/metadata fields, proof lanes, non-realtime snapshot labeling, and no speaker-proof claim.

Reuse Decision:

- Feature: CSV validation report export.
- Existing project pattern searched: `SourceValidation`, `PlaybackPreparation`, `DeviceStatusModel`, `PlaybackStatusModel`, `MetadataSidecar`, `WaveRelayAudioComponent`, `audio_surface_registry`, and `thread_map`.
- JUCE pattern searched: file save dialog, text output outside callback, `SystemClipboard`, and UI button command patterns.
- Realtime library index terms searched: `metadata`, `Dante`, `CoreAudio`, `CSV`, `FileChooser`, `FileOutputStream`, `text output`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: build CSV from non-realtime snapshots and copy the current report through a UI command.
- Rejected approaches: PDF report, report generation in the callback, callback synchronization for report data, hardware-proof inference from local meters/devices, and file-save UI inside the callback-host component.
- License/dependency status: existing JUCE dependency only; no external report/export dependency added.
- Callback reachability: none.
- Preparation required outside callback: source validation snapshot, device status snapshot, playback/SRC/bit-perfect summary, sidecar status, warning aggregation, and proof-lane labels.
- Operations forbidden in callback: report generation, CSV escaping, string formatting, file writing, file save dialogs, clipboard export, locks, logging, parser work, networking, and blocking waits.

Audit findings:

- `ValidationReport` is a pure UI-side model/exporter.
- CSV headers are stable and documented in `docs/testing/validation-report-schema.md`.
- `docs/testing/validation-report-sample.csv` demonstrates quote escaping and proof-lane separation.
- Report rows include `snapshot_source=non-realtime snapshot`.
- `ValidationReportTest` proves no `Speaker-proven` claim appears without hardware evidence.
- The current app command copies the no-source current-state report to clipboard because user source selection is not implemented yet.

Audit result:

- Pass for Phase 14 CSV validation report diagnostics.

## Phase 15 Local Multichannel Qualification Audit

Date: 2026-06-15

Scope:

- Offline local qualification runner in `scripts/run_local_qualification.sh`.
- Local qualification checklist and CSV schema in `docs/testing/local-multichannel-qualification.md`.
- Generated local qualification artifacts under `docs/testing/local-qualification-artifacts/`.
- Existing headless mono monitor, 32-channel 1:1 identity, 33-channel ignore, inactive-channel silence, fixture verification, and realtime guardrail evidence.

Reuse Decision:

- Feature: local multichannel qualification evidence.
- Existing project pattern searched: test harness, fixture generator, `PlaybackEngine` headless tests, `DeviceStatusModel`, BlackHole/DVS hints, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: Core Audio device selection and output-channel validation through existing `AudioDeviceManager`, `AudioIODevice`, and `AudioIODeviceType` patterns.
- Realtime library index terms searched: `BlackHole`, `CoreAudio`, `Dante`, `DVS`, `Sonic Sphere`, `30.1`, `AudioDeviceManager`, `AudioIODevice`, `capture`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: reuse existing headless render tests and guardrails, record optional Core Audio/BlackHole/DVS visibility outside the app process, and require external capture/human evidence before stronger labels.
- Rejected approaches: claiming physical proof from meters or virtual devices, adding a capture engine before user-file playback/device selection exists, custom CoreAudio backend abstraction, Dante integration, callback logging, route discovery, or capture file I/O.
- License/dependency status: existing JUCE dependency and Apple/macOS runtime tools only; BlackHole remains optional GPL-3.0 runtime test driver and is not vendored; DVS/Dante Controller remain commercial/manual-review runtime tools and are not used or vendored.
- Callback reachability: none.
- Preparation required outside callback: test execution, fixture verification, guardrail execution, device snapshot collection, human mono-monitor note, and optional virtual-device capture evidence.
- Operations forbidden in callback: test logging, capture file I/O, route discovery, device enumeration, DVS/Dante inspection, qualification label computation, UI calls, locks, allocation, parser work, networking, and blocking waits.

Audit findings:

- The runner fails if the full headless/unit suite, fixture verification, or realtime guardrail fails.
- The runner writes exact unavailable-device notes when BlackHole or DVS are not visible.
- The runner does not claim `Local-ready`, `Multichannel-ready`, Dante routing, or speaker proof without required external evidence.
- The app callback path and runtime audio code are unchanged by this phase.

Audit result:

- Pass for Phase 15 local multichannel qualification evidence.

## Phase 16 Dante/Sonic Sphere Production Gate Audit

Date: 2026-06-15

Scope:

- Offline production preflight runner in `scripts/run_production_preflight.sh`.
- Manual production gate runbook in `docs/testing/dante-sonic-sphere-production-gate.md`.
- Generated production preflight artifacts under `docs/testing/production-gate-artifacts/`.
- Explicit separation between automated preflight, Dante Controller route export, physical/capture channel identity proof, and soak evidence.

Reuse Decision:

- Feature: manual Dante/Sonic Sphere production gate.
- Existing project pattern searched: local qualification docs, PRD production gate, `docs/testing/wave-relay-objective-audio-test-gate-plan.md` Gate 16, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: no new JUCE pattern beyond existing non-callback device visibility through `AudioDeviceManager`, `AudioIODevice`, and `AudioIODeviceType`.
- Realtime library index terms searched: `Dante Virtual Soundcard`, `DVS`, `Dante Controller`, `CoreAudio`, `Sonic Sphere`, `30.1`, `BlackHole`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: manual runbook plus automated local preflight packet with explicit evidence boundaries.
- Rejected approaches: automated local proof of physical speaker output, automating Dante Controller route export, adding a Dante SDK dependency, adding a capture engine before product playback/device selection exists, network inspection in app code, callback evidence capture, and treating app meters or DVS visibility as physical proof.
- License/dependency status: existing JUCE dependency and Apple/macOS runtime tools only; DVS and Dante Controller are commercial/manual-review runtime tools and are not vendored; BlackHole remains optional GPL-3.0 runtime test driver and is not vendored.
- Callback reachability: none.
- Preparation required outside callback: production preflight, wired network setup, DVS/device setup, Dante Controller route export, channel-walk proof, physical/capture proof, and 30-minute soak.
- Operations forbidden in callback: route export, evidence capture, soak logging, Dante/DVS/network inspection, device snapshot collection, file I/O, UI calls, locks, allocation, parser work, networking, and blocking waits.

Audit findings:

- The production preflight runs local qualification plus Debug and Release builds.
- The generated production report keeps `Dante-ready`, `Dante-routed`, and `Speaker-proven` as `not claimed`.
- The generated result template requires route map, channel walk, physical/capture proof, and soak fields before stronger labels.
- The app callback path and runtime audio code are unchanged by this phase.

Audit result:

- Pass for Phase 16 manual Dante/Sonic Sphere production gate.

## Phase 17 Release Candidate Hardening Audit

Date: 2026-06-15

Scope:

- Release-candidate hardening runner in `scripts/run_release_candidate_hardening.sh`.
- Playback render hardening test in `tests/rt/PlaybackEngineHardeningTest.cpp`.
- Release-candidate hardening guidance in `docs/testing/release-candidate-hardening.md`.
- Generated release-candidate artifacts under `docs/testing/release-candidate-artifacts/`.
- Evidence aggregation from production preflight, local qualification, full test suite, fixture verification, realtime guardrail, Debug build, Release build, callback timing summary, invalid-input sweep, proof-lane summary, and known limitations.

Reuse Decision:

- Feature: release candidate hardening.
- Existing project pattern searched: all implemented audio surfaces in `docs/rt/audio_surface_registry.md`, `docs/rt/thread_map.md`, `PlaybackEngine` headless tests, production preflight, local qualification, fixture generator, guardrail scanner, and build scripts.
- JUCE pattern searched: existing `PositionableAudioSource`, `AudioBuffer`, `SmoothedValue`, and callback lifecycle usage only; no new JUCE runtime API was added.
- Realtime library index terms searched: `PlaybackEngine`, `renderOneToOne`, `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `SRC`, `memory`, `soak`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: bug-fix/evidence-only hardening using existing tests, scripts, and registry audits.
- Rejected approaches: late product features, broad refactor, hidden playback behavior changes, custom timing framework, custom memory profiler, capture engine, transport, device-selection flow, new dependency, and assigning stronger proof labels without matching evidence.
- License/dependency status: existing JUCE dependency and Apple/macOS runtime tools only; no new dependency added.
- Callback reachability: no new app callback code; the hardening test exercises existing callback-reachable `PlaybackEngine` paths in a test process.
- Preparation required outside callback: all timing, memory observation, report generation, build/test execution, release-label summary, and manual evidence collection.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, timing instrumentation, memory inspection, soak logging, parser work, networking, and blocking waits.

Audit findings:

- `PlaybackEngineHardeningTest` runs prepared-source 1:1 and mono render loops with preallocated buffers and reports average render time plus resident-memory observations.
- `run_release_candidate_hardening.sh` composes production preflight and writes release-candidate evidence artifacts.
- The generated hardening report keeps public release label as `not assigned`.
- UI smoke, local monitor, BlackHole capture, device disconnect/reconnect, DVS/Dante, and physical speaker proof remain manual/external gates.
- The app callback path and runtime audio code are unchanged by this phase.

Audit result:

- Pass for Phase 17 release-candidate hardening evidence.

## Basic Release Gate Audit

Date: 2026-06-15

Scope:

- Offline basic release-gate auditor in `scripts/run_release_gate_audit.sh`.
- Basic release-gate guide in `docs/testing/basic-release-gate-audit.md`.
- Generated release-gate artifacts under `docs/testing/release-gate-artifacts/`.
- Evidence classification against `docs/work-packages/wave-relay-implementation-work-package.md`, section 13.

Reuse Decision:

- Feature: basic release-gate evidence audit.
- Existing project pattern searched: release-candidate hardening, production preflight, local qualification, validation report diagnostics, source validation tests, playback engine tests, meter tests, status model tests, audio surface registry, and thread map.
- JUCE pattern searched: existing `PositionableAudioSource`, `AudioBuffer`, `SmoothedValue`, `AudioFormatManager`, `AudioFormatReader`, `AudioSourcePlayer`, and callback lifecycle usage only.
- Realtime library index terms searched: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `AudioTransportSource`, `BufferingAudioSource`, `SmoothedValue`, `AudioBuffer`, `SRC`, `bit-perfect`, `soak`, and `release`.
- Preferred approach: offline evidence matrix using existing tests, scripts, generated artifacts, registry entries, and known manual gates.
- Rejected approaches: adding playback behavior, adding UI file loading, adding device-selection UI, adding a capture engine, assigning a release label, custom SRC, custom transport, custom device backend, or hidden production-proof inference.
- Dependency/license status: existing JUCE dependency and Apple/macOS runtime tools only; no new dependency added.
- Callback reachability: no new app callback code.
- Preparation required outside callback: hardening run, report generation, release-gate classification, and manual evidence collection.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, parser work, networking, timing instrumentation, memory inspection, soak logging, and blocking waits.

Audit findings:

- The basic release-gate audit marks headless, unit, fixture, device-visible, and manual proof lanes separately.
- The generated report keeps public release label unassigned and keeps the strongest current automated evidence label at `Headless-buffer-proven`.
- The audit blocks a basic user playback release because UI file loading, runtime user-file playback, output-mode switching, device selection, expanded metadata tray, local monitor evidence, virtual-device capture, Dante route proof, and Sonic Sphere physical proof are absent.
- The app callback path and runtime audio code are unchanged by this audit.

Audit result:

- Pass for basic release-gate evidence classification.

## Risks And Mitigations Audit

Date: 2026-06-15

Scope:

- Offline risk-and-mitigation auditor in `scripts/run_risk_mitigation_audit.sh`.
- Risk-and-mitigation guide in `docs/testing/risk-mitigation-audit.md`.
- Generated risk artifacts under `docs/testing/risk-mitigation-artifacts/`.
- Evidence classification against `docs/work-packages/wave-relay-implementation-work-package.md`, section 15.

Reuse Decision:

- Feature: risk-and-mitigation evidence audit.
- Existing project pattern searched: risk list, release-gate audit, release-candidate hardening, production preflight, local qualification, realtime guardrail, audio surface registry, thread map, ADRs, validation diagnostics, playback tests, meter tests, metadata tests, and status tests.
- JUCE pattern searched: existing `PositionableAudioSource`, `AudioBuffer`, `SmoothedValue`, `AudioFormatManager`, `AudioFormatReader`, `AudioSourcePlayer`, and callback lifecycle usage only.
- Realtime library index terms searched: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `AudioTransportSource`, `BufferingAudioSource`, `SmoothedValue`, `AudioBuffer`, `SRC`, `bit-perfect`, `sidecar`, `metadata`, `parser`, `dependency`, `speaker proof`, and `release`.
- Preferred approach: offline risk-control matrix using existing evidence, proof lanes, registry entries, thread ownership, and known blockers.
- Rejected approaches: changing runtime audio behavior, adding playback features, weakening proof lanes, adding dependencies, custom SRC, custom transport, custom CoreAudio backend, Dante automation, capture engine, or assigning a release label.
- Dependency/license status: existing JUCE dependency and Apple/macOS runtime tools only; no new dependency added.
- Callback reachability: no new app callback code.
- Preparation required outside callback: release-gate audit execution, risk classification, report generation, and manual evidence collection.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, parser work, networking, timing instrumentation, memory inspection, soak logging, and blocking waits.

Audit findings:

- The risk audit maps all eight section 15 risks to current controls, evidence, and explicit stop conditions.
- Custom infrastructure, callback safety, proof-lane separation, sidecar non-mutation, parser/dependency review, and late-feature controls are active for the current product surface.
- High-channel Core Audio proof remains active-watch until stream/capture/route evidence exists.
- Sample-rate mismatch runtime proof remains blocked because user-file playback and approved SRC/playback output comparison are not enabled.
- Public release label remains unassigned.
- The app callback path and runtime audio code are unchanged by this audit.

Audit result:

- Pass for risks-and-mitigations evidence classification.

## Codex Execution Rules Audit

Date: 2026-06-15

Scope:

- Offline Codex execution-rules auditor in `scripts/run_codex_execution_rules_audit.sh`.
- Execution-rules guide in `docs/testing/codex-execution-rules-audit.md`.
- Generated execution artifacts under `docs/testing/codex-execution-artifacts/`.
- Evidence classification against `docs/work-packages/wave-relay-implementation-work-package.md`, section 16.

Reuse Decision:

- Feature: Codex execution-rules evidence audit.
- Existing project pattern searched: `AGENTS.md`, work-package execution rules, risk-and-mitigation audit, release-gate audit, release-candidate hardening, production preflight, local qualification, realtime guardrail, audio surface registry, thread map, ADRs, first setup verification, build scripts, and test scripts.
- JUCE pattern searched: existing `PositionableAudioSource`, `AudioBuffer`, `SmoothedValue`, `AudioFormatManager`, `AudioFormatReader`, `AudioSourcePlayer`, and callback lifecycle usage only.
- Realtime library index terms searched: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `AudioTransportSource`, `BufferingAudioSource`, `SmoothedValue`, `AudioBuffer`, `SRC`, `bit-perfect`, `sidecar`, `metadata`, `parser`, `dependency`, `speaker proof`, `release`, `audit`, and `execution`.
- Preferred approach: offline process-compliance matrix using existing evidence, registry entries, thread ownership, nested audit artifacts, tests, guardrails, and builds.
- Rejected approaches: changing runtime audio behavior, adding product features, weakening stop conditions, assigning a release label, adding dependencies, custom SRC, custom transport, custom CoreAudio backend, Dante automation, or capture engine.
- Dependency/license status: existing JUCE dependency and Apple/macOS runtime tools only; no new dependency added.
- Callback reachability: no new app callback code.
- Preparation required outside callback: risk audit execution, rule classification, report generation, and human review.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, parser work, networking, timing instrumentation, memory inspection, soak logging, and blocking waits.

Audit findings:

- The execution-rules audit maps all 13 section 16 rules plus the final "do not continue" rule to concrete evidence and future stop conditions.
- `AGENTS.md` was read for this audit.
- The generated report keeps public release label unassigned.
- The audit closes the current work-package trail without adding user playback, device selection, output-mode UI, virtual-device capture, Dante route proof, Sonic Sphere proof, or future milestone work.
- The app callback path and runtime audio code are unchanged by this audit.

Audit result:

- Pass for Codex execution-rules evidence classification.
