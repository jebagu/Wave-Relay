# ADR 0010: Bounded Mono Monitor Playback Mode

Date: 2026-06-14

## Status

Accepted.

## Context

Phase 10 requires mono monitor playback from all readable source channels. The work is callback-reachable through `PlaybackEngine::renderOneToOne`, so the implementation must not allocate, lock, format warnings, validate sources, read files, change output mode, or call UI code in the callback.

Searches performed:

- Existing project: `PlaybackEngine`, `MeterHandoff`, `PlaybackPreparation`, `audio_surface_registry`, `thread_map`.
- JUCE: `AudioBuffer`, `FloatVectorOperations`, `SmoothedValue`.
- Realtime index terms: `AudioBuffer`, `FloatVectorOperations`, `Decibels`, `SRC`, `CoreAudio`, `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`.

## Decision

Add an explicit `PlaybackOutputMode` to `PlaybackEngine`. Default mode remains 1:1. Mono monitor mode is configured only outside the callback.

In mono monitor mode, `PlaybackEngine`:

- Clears all callback outputs first.
- Pulls the already-prepared source into the preallocated scratch buffer.
- Sums all finite readable source scratch channels, including channels above CH032.
- Writes the sum to output channel 1 only.
- Leaves every other output channel silent.
- Publishes the existing bounded meter stats after rendering.

The mono sum is intentionally unnormalized. It is not bit-perfect.

## Rejected Options

- Stereo downmix output: explicitly out of scope for this monitor mode.
- Hidden normalization: rejected because it would hide gain changes and complicate truthful bit-perfect status.
- Bass management: rejected because it is a separate rendering decision.
- SRC: rejected because this phase does not address sample-rate conversion.
- `SmoothedValue`: searched but not used because this slice does not implement volume.
- `FloatVectorOperations`: searched but not used because the deterministic sum is small, direct, and easier to audit.

## Consequences

- 1:1 mode behavior remains the default.
- Mono monitor mode needs only output channel 1.
- Sources wider than 32 channels contribute to mono monitor playback when their channels are readable in prepared-source scratch.
- Future UI controls must add a separate handoff audit before changing output mode from user interaction.

## Verification

- `tests/rt/PlaybackEngineMonoDownmixTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- Debug and Release Xcode builds
- Callback-symbol audit
- Forbidden-operation audit
