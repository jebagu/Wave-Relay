# ADR-0003: JUCE Device Status First

Status:

- accepted

Date:

- 2026-06-13

## Context

Phase 3 needs visible Core Audio output facts before playback, routing, or device selection exists. The UI should show whether the current output path looks stereo-capable, whether a logical 32-output device is visible, and whether known runtime devices such as Dante Virtual Soundcard or BlackHole appear in JUCE's available output list.

This milestone must not fetch device facts from the audio callback, reconfigure devices from the callback, or treat runtime device names as proof of physical Sonic Sphere output.

## Options Considered

- Use JUCE `AudioDeviceManager`, `AudioIODevice`, and `AudioIODeviceType` for current-device facts and available output-device names.
- Add a custom Core Audio enumeration layer now.
- Add direct Core Audio stream-configuration validation now.
- Add device selection or reconfiguration UI while adding display status.

## Decision

Use JUCE device-manager APIs first for display-only device status.

`WaveRelayAudioComponent` collects current-device facts outside the callback, and `Source/ui/DeviceStatusModel.*` formats those facts into status text. Device-list scanning happens on the UI side at startup and when JUCE's `AudioDeviceManager` broadcasts changes.

Direct Core Audio stream-configuration validation is deferred until a later routing/device-validation milestone proves JUCE's visible channel counts are insufficient for real 30/31/32-channel production output.

## Consequences

- The app now shows the current output device, visible and active output counts, sample rate, buffer size, known output-device names, and DVS/BlackHole hints.
- DVS and BlackHole detection is intentionally a name hint only.
- The current output-channel count comes from JUCE-visible device facts, not a custom HAL abstraction.
- The audio callback remains silence-only and does not call into device status code.

## Real-Time Impact

No new callback behavior is introduced. `prepareToPlay`, `getNextAudioBlock`, and `releaseResources` remain the only callback entry points in project-owned code. Device enumeration, device-name scanning, and UI label updates are outside the callback.

Callback-forbidden operations for this feature include Core Audio/JUCE device enumeration, `scanForDevices`, device reconfiguration, device-name scanning, UI updates, logging, allocation, file I/O, parsing, networking, locks, and blocking waits.

## Reuse Decision

- Feature: Core Audio device enumeration and status.
- Existing project pattern searched: current JUCE `AudioDeviceManager` usage in `Source/WaveRelayAudioComponent.*`, Phase 2 callback boundary, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `AudioDeviceManager`, `AudioIODevice`, `AudioIODeviceType`, `ChangeListener`, Core Audio device types, `scanForDevices`, `getDeviceNames`, `getOutputChannelNames`, and `getActiveOutputChannels`.
- Realtime library index terms searched: `CoreAudio`, `CoreAudio Device Enumeration`, `Dante Virtual Soundcard`, `DVS`, `CoreAudio multichannel format negotiation`, `BlackHole`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: JUCE device manager first, direct Core Audio stream-configuration check only if JUCE is insufficient for true 30/31/32-channel counts.
- Rejected approaches: custom Core Audio backend abstraction, device reconfiguration inside the callback, polling device scans from the callback, and treating device-name hints as physical output proof.

## Dependency And License Status

This uses existing JUCE modules and Apple/Core Audio runtime exposure through JUCE. DVS is a runtime commercial dependency and is not vendored. BlackHole, if installed, is only detected by runtime device name and is not vendored. No external dependency was added.

## Tests And Verification

- `tests/ui/DeviceStatusModelTest.cpp` covers empty status, built-in stereo output, logical 32-plus output, BlackHole hints, and DVS hints.
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

## Supersedes Or Superseded By

- Builds on ADR-0002.
- A later device-routing or production-output ADR may supersede the visible-count strategy if direct Core Audio stream configuration is required.
