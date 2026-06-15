# ADR 0011: JUCE-Smoothed Master Gain And Truth Status

Date: 2026-06-14

## Status

Accepted.

## Context

Phase 11 requires global volume, smoothing, and truthful bit-perfect/SRC status. Gain is callback-reachable. Status computation and formatting must not be callback-reachable.

Searches performed:

- Existing project: `PlaybackEngine`, `DeviceStatusModel`, `PlaybackPreparation`, `audio_surface_registry`, `thread_map`.
- JUCE: `SmoothedValue`, `AudioProcessorValueTreeState`, `SliderAttachment`, `ButtonAttachment`, `Decibels`, `applyGainRamp`.
- Realtime index terms: `SmoothedValue`, `Decibels`, `SRC`, `resampler`, `r8brain`, `libsamplerate`, `SpeexDSP`, `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`.

## Decision

Use JUCE `SmoothedValue<float, juce::ValueSmoothingTypes::Linear>` inside `PlaybackEngine` for callback-side master-gain smoothing. The UI writes an atomic target through `setMasterGainOutsideCallback`. The callback loads that target, advances the JUCE smoother, applies scalar gain to the already-rendered output samples, and then publishes meter stats.

Use `PlaybackStatusModel` outside the callback for playback truth:

- Bit-perfect is true only when a source is prepared, output mode is 1:1, source/device sample rates match, master volume is unity, and SRC is not active.
- Mono monitor playback is not bit-perfect.
- Non-unity volume is not bit-perfect.
- SRC ON is not bit-perfect.
- SRC unavailable for a sample-rate mismatch is explicit and not bit-perfect.

## Rejected Options

- Custom smoothing system: rejected in favor of JUCE `SmoothedValue`.
- Custom SRC or external SRC dependency: rejected for the basic release; future SRC requires its own ADR and approval.
- Hidden conversion: rejected because status must be visible and truthful.
- Blocking sample-rate mismatch solely in this status model: rejected because future approved JUCE SRC may allow playback while showing SRC/not-bit-perfect.
- Callback status formatting or UI reads: rejected by realtime rules.

## Consequences

- Volume changes are smoothed in the callback without allocation or locks.
- Meters reflect post-volume output because meter publication happens after gain is applied.
- The app can show status truth before full user-file playback exists.
- SRC remains status-only in this slice; no SRC engine exists.

## Verification

- `tests/rt/PlaybackEngineVolumeTest.cpp`
- `tests/ui/PlaybackStatusModelTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- Debug and Release Xcode builds
- Callback-symbol audit
- Forbidden-operation audit
