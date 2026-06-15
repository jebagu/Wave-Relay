# ADR 0007: JUCE Playback Preparation Architecture Before Callback Pull

Date: 2026-06-14

## Status

Accepted for Phase 7 preparation only. This does not approve audible playback or callback reader pulls.

## Context

Phase 7 needs a prepared playback architecture for future user-file playback. The project already validates WAV-family files and deterministic multi-mono folders with JUCE readers, but it still renders silence from the audio callback. The next step is to define the transport, buffering, channel-bus, seek/reset, and underrun policy before any source is connected to the callback.

## Reuse Decision

Feature:

- Prepared playback and buffer/transport strategy for validated sources.

Existing project patterns searched:

- `Source/ui/SourceValidation.*`
- `Source/rt/AudioKernel.*`
- `Source/WaveRelayAudioComponent.*`
- `tests/ui/SourceValidationTest.cpp`
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`

JUCE classes, tutorials, and module terms searched:

- `AudioFormatReaderSource`
- `AudioTransportSource`
- `BufferingAudioSource`
- `TimeSliceThread`
- `AudioFormatManager`
- `AudioFormatReader`
- `AudioBuffer`
- `AbstractFifo`

Realtime library index terms searched:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- `AudioTransportSource`
- `AudioFormatReaderSource`
- `BufferingAudioSource`
- `TimeSliceThread`
- `SPSC`
- `lock-free`
- `AbstractFifo`
- `CHOC SPSC FIFO`

Preferred implementation:

- Keep Phase 7 as value-type preparation state in `Source/ui/PlaybackPreparation.*`.
- Prefer future JUCE `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread` before any custom transport or buffering code.
- Keep a 32-channel program bus and a mono downmix bus explicit in preparation state.
- Treat seek/reset as pending operations that must be applied outside the callback until a later callback-safety audit approves the exact handoff.
- Treat underrun as silence rather than stale or undefined audio.

Rejected implementation:

- Custom transport.
- Custom ring buffer.
- Custom lock-free queue.
- CHOC/rigtorp/moodycamel SPSC dependencies in this phase.
- Callback-side file open, reader creation, transport construction, buffering setup, logging, locking, allocation, or warning formatting.

License and dependency status:

- Uses the existing JUCE dependency only. JUCE remains AGPLv3/commercial under the existing project dependency.
- No external queue, FIFO, decoder, or transport dependency is added.

Callback reachability:

- No new callback-reachable playback code is added.
- `PlaybackPreparation` is a UI/background-side value model and is not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Callback pull from a prepared source is not approved until a later audit proves source lifetime, buffering behavior, underrun handling, and seek/reset handoff safety.

Preparation required outside callback:

- Reader creation.
- Reader-source ownership.
- Transport and buffering setup.
- Time-slice thread startup/shutdown.
- Source snapshot creation.
- Seek/reset application.
- Warning/result formatting.

Forbidden inside callback:

- File I/O.
- Reader construction/destruction.
- Transport/source setup.
- Buffering-source setup.
- Queue allocation.
- Locking or blocking waits.
- Logging.
- Filesystem scans.
- Warning string mutation.

Tests and guardrails:

- `tests/ui/PlaybackPreparationTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- Callback-symbol and forbidden-operation audit before closing Phase 7.

## Consequences

- The project now has a tested current-state model for future playback preparation without enabling playback.
- The audio callback remains silence-only.
- Phase 8 can audit the exact callback-reachable architecture before connecting JUCE source pulls.
- Any future departure from the JUCE transport/source/buffering path needs a new Reuse Decision.
