# ADR-0004: Bounded Internal Channel-Walk Test Signal

Status:

- accepted

Date:

- 2026-06-13

## Context

Phase 4 needs deterministic internal test-signal infrastructure for future routing proof. The immediate requirement is a 32-channel channel walk that can prove CH001 through CH032 activation order, silence on inactive outputs, and a single active channel per sample frame.

This is not production playback, routing, metering, or hardware acceptance. The app must remain silence-only by default until a later milestone adds an explicit development/test gate or runtime control path.

## Options Considered

- Add a small bounded generator under `Source/rt` and expose it through `AudioKernel` for tests and future gated callback use.
- Use JUCE `dsp::Oscillator`.
- Use a synthesizer or arbitrary test-tone engine.
- Use file-backed test audio.
- Add UI controls to enable the signal immediately.

## Decision

Use a small bounded `InternalTestSignal` class under `Source/rt`.

The generator prepares channel count, channel duration, amplitude, and per-channel phase increments before rendering. Rendering clears the provided output region, writes a simple square-wave test tone to exactly one active channel per sample frame, and advances a bounded channel schedule from CH001 through CH032.

`AudioKernel` exposes `renderChannelWalkTestSignal` for offline tests and future explicitly gated callback use. The default app callback still calls `renderSilence`.

## Consequences

- The channel-walk surface is deterministic, testable, and uses the same raw output-channel pointer surface as future program-bus work.
- No file source, synthesizer, allocator, or DSP dependency was added.
- Future UI/runtime enabling still requires a separate callback-safe handoff decision.
- Physical Dante/Sonic Sphere proof remains outside this slice.

## Real-Time Impact

`InternalTestSignal::renderChannelWalk` is callback-safe by construction: bounded loops, fixed-size arrays, no allocation, no locks, no file I/O, no logging, no formatting, no UI calls, no device queries, no networking, no parsing, and no blocking waits.

The app default remains silence-only, so current manual launch behavior should still be silent.

## Reuse Decision

- Feature: bounded internal test tone and 32-channel channel walk.
- Existing project pattern searched: `AudioKernel`, `AudioKernelSilenceTest`, current `Source/rt` rules, registry entries, and the callback host.
- JUCE pattern searched: `dsp::Oscillator`, `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`, `AudioSource`, and `AudioSourcePlayer`.
- Realtime library index terms searched: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `Sonic Sphere`, `30.1`, `Dante`, `CoreAudio render callback constraints`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: simple bounded precomputed generator over the existing kernel output surface.
- Rejected approaches: arbitrary synthesizer, file-backed test source, logging from callback, custom routing layer, and adding a JUCE DSP module solely for a fixed square-wave channel walk.

## Dependency And License Status

Uses existing JUCE project modules only. No external dependency was added. The shared realtime index notes JUCE 8+ is AGPL-3.0/commercial.

## Tests And Verification

- `tests/rt/InternalTestSignalChannelWalkTest.cpp` verifies CH001 through CH032 order, exactly one active channel per sample frame, inactive-output silence, guard-sample preservation, and wrap back to CH001.
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

## Supersedes Or Superseded By

- Builds on ADR-0002.
- A later routing, meter, or runtime test-mode ADR may add an explicit UI or command gate for enabling this signal in the app callback.
