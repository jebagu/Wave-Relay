# ADR 0009: Bounded Latest Peak Meter Handoff

Date: 2026-06-14

## Status

Accepted.

## Context

Phase 9 requires an always-visible 32-channel program meter and mono downmix meter. The meter publication path is callback-reachable through `PlaybackEngine::renderOneToOne`, so it must not allocate, lock, format strings, call UI code, perform file I/O, start telemetry, or make physical-output claims.

Searches performed:

- Existing project: `PlaybackEngine`, `AudioKernel`, `InternalTestSignal`, `DeviceStatusModel`, `PlaybackPreparation`, `audio_surface_registry`, `thread_map`.
- JUCE: `AudioBuffer`, `FloatVectorOperations`, `Decibels`, `dsp::BallisticsFilter`.
- Realtime index terms: `VU`, `PPM`, `LUFS`, `R128`, `BS.1770`, `true peak`, `dBTP`, `BallisticsFilter`, `SPSC`, `seqlock`, `latest value`, `CHOC SPSC FIFO`, `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`.

## Decision

Use fixed latest-value atomics in `MeterHandoff` for:

- 32 program-channel peak values.
- 32 program-channel clip counts.
- Mono downmix peak.
- Mono clip count.
- Non-finite count.
- Sequence number.

Use bounded callback-side sample scans only. The program meter scans the output buffer region for CH001-CH032 after 1:1 routing. The mono downmix meter scans the prepared-source scratch buffer across readable source channels, including channels above CH032, so mono activity can reflect over-wide files without routing those channels to program outputs.

Use `juce::Decibels` only in `MeterDisplayModel` on the UI side. Use a JUCE `Timer` in `WaveRelayAudioComponent` to poll snapshots and update display text at UI cadence.

## Rejected Options

- `juce::dsp::BallisticsFilter`: searched but not used because this phase implements block peak and clip indicators, not VU or PPM ballistics.
- LUFS, BS.1770, true peak, or dBTP: out of scope and too expensive/semantically different for this slice.
- CHOC SPSC FIFO, custom seqlock, or lock-free queue: unnecessary for latest display values and would add new infrastructure.
- Network or IPC telemetry: explicitly out of scope and forbidden from callback.
- UI drawing or string formatting from callback: violates the realtime rules.

## Consequences

- Meter values are latest-block indicators, not calibrated loudness, VU, PPM, true-peak, or physical speaker proof.
- The callback does bounded peak/clip/non-finite math and atomic stores.
- Source scratch for over-32-channel mono visibility is allocated outside the callback when a prepared source is configured.
- Future richer metering must add a new Reuse Decision and registry update before implementation.

## Verification

- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/check_rt_audio.sh`
- Debug and Release Xcode builds
- Callback-symbol audit
- Forbidden-operation audit
