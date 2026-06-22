# Source/ui

Message-thread UI and non-realtime helper code belongs here.

Current implementation:

- `DeviceStatusModel` summarizes current Core Audio output facts for UI display and tests.
- DVS and BlackHole detection are visibility hints only, not proof of Dante routing or physical Sonic Sphere output.
- `SourceValidation` opens WAV-family files and deterministic multi-mono folders with JUCE readers for validation only, accepts exactly one unambiguous `CH###` token anywhere in each multi-mono filename stem, and formats selected-source status.
- `PlaybackPreparation` turns valid source facts into a value-type prepared playback state, owns request-id background preparation snapshots, decodes selected sources into memory on the background path, and records the U3/U4 source-handoff rule: decoded `juce::MemoryAudioSource` is the only approved callback source shape, while file-backed reader/transport/buffering sources are rejected for direct callback pulls.
- `MeterDisplayModel` formats timer-polled meter snapshots for the UI. Formatting is UI-side only.
- `MeterOutputSettings` owns persisted source-lane meter-output settings; `OrbisonicSourceLaneTelemetry` publishes CH001-CH030 source-lane meter snapshots to Orbisonic telemetry from the UI/control plane only.
- `PlaybackStatusModel` computes playback graph policy, bit-perfect, SRC, monitor-mode, and volume status outside the audio callback.
- `MetadataSidecar` parses JSON/XML/YAML sidecars for read-only display outside the audio callback.
- `WaveRelayAudioComponent` composes a single-window utility shell with always-visible source, output, playback, metadata, warning, report, and meter sections.
- `ValidationReport` formats non-realtime source/device/playback/metadata snapshots as CSV diagnostics with proof-lane labels.
- Source selection, validation, decode, and playback preparation can install a stopped runtime source through the decoded-memory handoff; Play, Pause, Stop, progress-following Seek, `1:1 discrete`, and `Mono downmix` controls operate on that decoded-memory source through UI-side playback graph policy.

Allowed work:

- Components and painting.
- File choosers.
- Single-file and multi-mono folder validation on the background preparation path.
- Request replacement/cancel semantics where stale preparation completions are ignored.
- File loading and decoding outside the audio callback.
- Playback preparation state modeling on the UI/background side.
- Decoded-memory source ownership and quiesced source-handoff setup for stopped runtime playback.
- Transport controls for decoded-memory runtime playback; Stop and Seek quiesce the callback before source read-position mutation.
- Progress readout formatting and seek-slider mutation from callback-published atomics.
- Output-mode controls for decoded-memory runtime playback; mono downmix must remain visibly monitor-only and not bit-perfect.
- Display adapters.
- Timer-driven UI polling of audio telemetry.
- Meter snapshot formatting after the callback publishes bounded meter state.
- Orbisonic source-lane telemetry publication from timer-polled meter snapshots. Registry/shared-memory writes must remain outside the audio callback.
- UI-only warning aggregation from display-model summaries.
- Playback graph policy and Playback/SRC/bit-perfect status formatting from non-realtime state.
- Read-only metadata sidecar discovery, parsing, album-art path checks, and channel-label display.
- Validation report snapshot formatting and CSV escaping outside the audio callback.
- `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread` may be studied or used outside the callback only; they are not approved as callback-reachable file-backed playback sources.

This code must not be called from the audio thread.
