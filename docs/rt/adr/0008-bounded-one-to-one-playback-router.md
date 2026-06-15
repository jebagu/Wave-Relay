# ADR 0008: Bounded 1:1 Prepared-Source Playback Router

Date: 2026-06-14

## Status

Accepted for Phase 8 callback routing. User-file playback UI and file-backed source handoff are still not approved.

## Context

Phase 8 needs 1:1 playback behavior for channels 1 through 32. The project now has source validation and playback preparation state, but no UI file-loading workflow or source handoff. The callback may route audio only if source creation, source lifetime, active output counts, start/stop, and seek are all prepared outside the callback.

JUCE provides useful source abstractions, but the exact file-backed classes are not all callback-safe under this repo's current hard rules:

- `AudioFormatReaderSource::getNextAudioBlock` reads from the reader and can perform file-backed work in the callback.
- `BufferingAudioSource::getNextAudioBlock` uses internal callback locks.
- `AudioTransportSource::getNextAudioBlock` uses an internal callback lock.

Those classes remain useful for future non-callback setup and study, but Phase 8 cannot treat them as a fully approved callback path for user-file playback.

## Reuse Decision

Feature:

- 1:1 playback for channels 1 through 32.

Existing project patterns searched:

- Phase 7 `Source/ui/PlaybackPreparation.*`
- `Source/rt/AudioKernel.*`
- `Source/WaveRelayAudioComponent.*`
- `tests/rt/InternalTestSignalChannelWalkTest.cpp`
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`

JUCE classes and module terms searched:

- `AudioSource`
- `PositionableAudioSource`
- `AudioBuffer`
- `AudioFormatReaderSource`
- `BufferingAudioSource`
- `AudioTransportSource`
- `FloatVectorOperations`

Realtime library index terms searched:

- `JUCE`
- `AudioBuffer`
- `FloatVectorOperations`
- `CoreAudio`
- `Dante`
- `BlackHole`
- `Sonic Sphere`
- `30.1`
- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`

Preferred implementation:

- Add a small callback-reachable `Source/rt/PlaybackEngine.*`.
- Use JUCE `PositionableAudioSource` as the prepared-source interface.
- Allocate a JUCE `AudioBuffer<float>` scratch buffer in `prepare`, outside rendering.
- Clear all output channels first.
- Pull only from an already-prepared source when playback is started and output capacity is sufficient.
- Copy at most the first 32 source channels to matching output channels.
- Silence channels above the active 1:1 program width.
- Block to silence and do not pull source audio when active output capacity is insufficient.
- Block to silence and do not resize if the callback asks for a block larger than the prepared scratch capacity.

Rejected implementation:

- Custom decoder.
- File I/O in callback.
- Hidden channel remap.
- Hidden gain.
- Callback-side source validation.
- Callback-side reader/source construction.
- Callback-side seek/start/stop setup.
- Callback use of `AudioFormatReaderSource`, `BufferingAudioSource`, or `AudioTransportSource` for user-file playback before a later source-handoff audit.

License and dependency status:

- Uses existing JUCE modules only.
- No external decoder, queue, FIFO, transport, or buffering dependency is added.

Callback reachability:

- `WaveRelayAudioComponent::getNextAudioBlock` now calls `PlaybackEngine::renderOneToOne`.
- With no prepared source configured, the callback clears to silence.
- `PlaybackEngine` is callback-reachable.
- Source validation and playback preparation remain outside callback.

Preparation required outside callback:

- Validate source metadata.
- Build/own any file-backed reader/source.
- Set the prepared source pointer.
- Set source channel count.
- Set active output count.
- Start/stop playback.
- Apply seek.
- Allocate scratch buffers via `prepare`.

Forbidden inside callback:

- File open or reader creation/destruction.
- Source validation.
- Warning formatting.
- UI calls.
- Device enumeration or reconfiguration.
- Scratch resize.
- Locking.
- Logging.
- Parser work.

Tests and guardrails:

- `tests/rt/PlaybackEngineOneToOneTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- Callback-symbol and forbidden-operation audit before closing Phase 8.

## Consequences

- The app callback now has a playback-capable 1:1 router, but no UI/user-file source is wired into it.
- Phase 8 proves channel mapping, 33-channel ignore behavior, output-capacity blocking, start/stop/seek behavior, and no callback resize behavior with test sources.
- A later source-handoff phase must prove exact file-backed source lifetime, buffering, underrun behavior, and callback safety before user-file playback is enabled.
