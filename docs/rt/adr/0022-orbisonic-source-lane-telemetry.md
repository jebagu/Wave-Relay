# ADR 0022: Orbisonic Source-Lane Telemetry

Date: 2026-06-17

## Status

Accepted.

## Context

Wave Relay needs to publish source-lane meter state into the Orbisonic telemetry ecosystem so a later Orbital View Turbo consumer can render the 30 Sonic Sphere program lanes. The current local meter surface is callback-published through `MeterHandoff` and timer-polled by UI code. The audio callback must not create or touch shared memory, registry records, JSON, filesystem paths, SwiftUI, sockets, locks, waits, or logging.

Searches performed:

- Existing project: `MeterHandoff`, `PlaybackEngine`, `MeterDisplayModel`, `MeterStripComponent`, `WaveRelayAudioComponent`, `audio_surface_registry`, `thread_map`.
- JUCE: `ApplicationProperties`, `PropertiesFile`, `ComboBox`, `Label`, `Timer`, existing `AudioBuffer`/`BallisticsFilter` meter path.
- Realtime index and Orbisonic telemetry references: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `sourceLaneMeters`, `speakerMeters`, `ProcessLocalLatestSlot`, `shared-memory`, `SPSC`, `seqlock`, `latest value`, `VU`, `PPM`, `LUFS`, `R128`, `true peak`, `dBTP`.

## Decision

Add a Wave Relay UI/control-plane Orbisonic telemetry provider that publishes one `sourceLaneMeters` latest-frame slot using the documented Orbisonic POSIX shared-memory and registry ABI.

The provider maps the existing meter snapshot as:

- `CH001` through `CH030` to source lane IDs `1` through `30`.
- LFE/source channel 31 is not published.
- Unused channel 32 is not published.
- RMS, peak, and clip values reuse the existing Wave Relay meter snapshot.

Add a Settings-tab `Meter Outputs` panel. The persisted defaults are:

- App meter reads: `Source lane meters`.
- Orbisonic telemetry publishes: `Source lane meters`.

`Speaker meters` remains roadmap-only in this slice to avoid publishing source-origin data as speaker/output truth.

## Rejected Options

- Import the Swift `OrbisonicTelemetryKit` package into the JUCE C++ app: rejected for this slice because it would add language/toolchain coupling and does not improve callback safety.
- Publish source-lane values through `speakerMeters` for immediate Orbital View Turbo rendering: rejected because it mislabels origin meters as destination meters.
- Publish from the audio callback: forbidden.
- Add LUFS, true peak, PPM, custom VU ballistics, or a new metering dependency: out of scope.

## Consequences

- Wave Relay now exposes a real Orbisonic telemetry provider for source-lane frames.
- Current Orbital View Turbo may not display this slot until a later consumer update adds `sourceLaneMeters` support.
- The audio callback remains limited to existing bounded meter publication.
- Telemetry writes, registry JSON, shared-memory mapping, settings persistence, and UI labels are owned outside the realtime path.

## Verification

- `scripts/run_tests.sh`
- `tests/ui/MeterOutputSettingsTest.cpp`
- `tests/ui/OrbisonicSourceLaneTelemetryTest.cpp`
- Required follow-up gates: `scripts/check_rt_audio.sh`, Debug build, and Release build.
