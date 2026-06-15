# ADR 0013: Background Source Preparation Ownership

Date: 2026-06-15

## Status

Accepted for Milestone U2. Runtime user-file playback and callback source handoff are still not approved.

## Context

Milestone U2 needs a safe path for user-selected source validation and preparation before playback is connected. U1 added source-open controls, but broad folder validation could not run on the message thread without progress/cancel ownership. The project also needs a clear owner for future sidecar discovery and album-art path checks before the expanded metadata UI arrives.

The audio callback must not wait on validation, scan folders, create readers, parse sidecars, decode images, update UI, or receive file-backed source pointers in this milestone.

## Decision

Use `Source/ui/PlaybackPreparation.*` as the background/preparation ownership boundary for selected source work.

The U2 coordinator:

- starts a new request id for every source selection;
- returns an immediate `preparing` snapshot for UI display;
- validates single files and multi-mono folders off the message thread;
- converts valid validation results into prepared value-state only;
- posts completion back to the message thread when JUCE events are available;
- ignores stale completions when a newer source selection replaces an older request;
- keeps playback handoff disconnected.

Sidecar discovery, album-art path checks, and image decode are assigned to the same background/preparation lane for later milestones. U2 does not implement expanded metadata tray behavior or image decode.

## Alternatives Considered

- Message-thread broad folder validation: rejected because it can freeze the UI and has no cancel/progress ownership.
- Audio-thread validation/preparation: rejected by the realtime policy.
- Custom transport, decoder, ring buffer, queue, or source handoff: rejected because U2 is not a playback connection milestone.
- Joining worker threads from the UI or audio path: rejected because it can block shutdown or responsiveness.

## Reuse Decision

- Feature: background source validation and prepared value-state ownership.
- Existing project pattern searched: `Source/ui/SourceValidation.*`, `Source/ui/PlaybackPreparation.*`, `Source/WaveRelayAudioComponent.*`, `docs/rt/audio_surface_registry.md`, and `docs/rt/thread_map.md`.
- JUCE pattern searched: `AudioFormatManager`, `AudioFormatReader`, `FileChooser`, `MessageManager::callAsync`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`.
- Realtime library index terms searched: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `JUCE`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `AudioBuffer`, `FloatVectorOperations`, `SRC`, `resampler`, `CoreAudio`, `Dante`, `DVS`, `BlackHole`, `metadata`, `JSON`, `XML`, and `YAML`.
- Preferred approach: existing JUCE validation and prepared value-state, wrapped by a request-id background coordinator.
- Rejected approaches: custom decoder, custom transport, custom queue, callback file I/O, callback validation, callback sidecar parsing, callback image decode, and hidden playback handoff.
- License/dependency status: existing JUCE modules and C++ standard library only; no new external dependency.
- Callback reachability: none from this milestone.
- Preparation required outside callback: source validation, folder scans, sidecar discovery, album-art path checks, reader/source creation, prepared value-state construction, and future seek/reset work.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, parser work, image decode, source replacement, report generation, and waits.
- Tests required: source replacement/cancel model tests, preparation completion/failure tests, stale-result-ignore tests, realtime guardrail, and Debug build.

## Consequences

- Broad multi-mono folder validation can become user-facing without blocking the message thread.
- Only current request completions update UI state.
- Prepared value-state may exist on the UI side, but no `PlaybackEngine` source pointer is configured.
- A later U3 audit is still required before any file-backed source chain can become callback-reachable.
