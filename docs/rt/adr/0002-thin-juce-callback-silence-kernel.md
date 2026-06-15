# ADR-0002: Thin JUCE Callback With Silence Kernel

Status:

- accepted

Date:

- 2026-06-13

## Context

Phase 2 needs the first audio callback boundary, but product playback, routing, metering, SRC, device-selection UI, telemetry, and sidecar parsing are still out of scope. The callback must output silence only and make the callback-to-kernel boundary auditable before more audio behavior is added.

## Options Considered

- Use JUCE `AudioDeviceManager`, `AudioSourcePlayer`, and `AudioSource`, then delegate `getNextAudioBlock` to a small `Source/rt` silence kernel.
- Use `juce::AudioAppComponent`.
- Create a custom CoreAudio backend or custom callback abstraction.
- Add file playback or metering while creating the callback.

## Decision

Use JUCE `AudioDeviceManager`, `AudioSourcePlayer`, and `AudioSource` for the callback lifecycle. Keep the callback host in `Source/WaveRelayAudioComponent.*` and delegate callback work to `wave_relay::rt::AudioKernel` in `Source/rt`.

The current kernel behavior is only silence generation. It performs bounded writes to the output buffers supplied by JUCE and does not allocate, lock, log, call UI, touch files, parse, wait, use networking, or reconfigure devices.

## Consequences

- The app now opens the default JUCE output path and produces silence.
- The callback boundary is visible and testable before playback or routing is introduced.
- The implementation avoids `juce_audio_utils` for now because `AudioAppComponent` pulled in processor/plugin GUI dependencies that are unnecessary for a silence-only callback.
- Future product audio must extend the existing callback/kernel boundary instead of adding parallel callback paths.

## Real-Time Impact

`getNextAudioBlock` is now callback-reachable. It performs a null-buffer check and delegates to `AudioKernel::renderSilence`. The kernel performs bounded channel/sample loops and writes zero to the active output region.

No file I/O, allocation, locks, logging, UI calls, parsing, networking, waits, or device reconfiguration are callback-reachable in the project-owned code.

## Reuse Decision

- Feature: thin callback and silence kernel.
- Existing project pattern searched: Phase 1 JUCE skeleton, generated Xcode project, `docs/rt`, and guardrail scripts.
- JUCE pattern searched: `AudioAppComponent`, `AudioDeviceManager`, `AudioSourcePlayer`, `AudioSource`, `AudioSourceChannelInfo`, `prepareToPlay`, `getNextAudioBlock`, `releaseResources`, `AudioBuffer`, and `FloatVectorOperations`.
- Realtime library index terms searched: `JUCE`, `AudioBuffer`, `FloatVectorOperations`, `CoreAudio render callback constraints`, `CoreAudio / AudioUnit / HAL`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE callback lifecycle with a project-owned, bounded silence kernel.
- Rejected approaches: custom CoreAudio backend, custom transport, file playback, meters, device routing UI, logging, allocation, or UI work from callback.

## Dependency And License Status

Added JUCE `juce_audio_basics` and `juce_audio_devices` modules from `/Users/jeremyguillory/Documents/vibecode-JUCE/modules`. The shared realtime index notes JUCE 8+ is AGPL-3.0/commercial; closed-source distribution requires an appropriate commercial JUCE license or another compliant licensing path. No external dependency was added.

## Tests And Verification

- `scripts/run_tests.sh` compiles and runs `tests/rt/AudioKernelSilenceTest.cpp`.
- The silence stress test covers block sizes 16, 32, 64, 128, 256, 512, 1024, and 2048 at 44.1 kHz, 48 kHz, and 96 kHz.
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`

## Supersedes Or Superseded By

- Builds on ADR-0001.
