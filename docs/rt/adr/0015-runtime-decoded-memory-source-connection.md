# ADR 0015: Runtime Decoded Memory Source Connection

Status: accepted

Date: 2026-06-15

## Context

Milestone U4 connects validated user sources to `PlaybackEngine` without adding transport controls yet. ADR 0014 accepted only a fully decoded `juce::MemoryAudioSource` as the callback-reachable source shape.

## Decision

Runtime user-source connection uses this handoff:

1. The background preparation path validates the selected source.
2. The same background path decodes the selected source into a `juce::AudioBuffer<float>`.
3. The UI thread receives a shared decoded buffer result.
4. `WaveRelayAudioComponent` detaches the JUCE audio callback, clears the old runtime source, installs a `juce::MemoryAudioSource`, calls `PlaybackEngine::setPreparedSource`, leaves the engine stopped, and reattaches the callback.
5. Transport remains stopped/silent until U5 adds play/pause/stop/seek controls.

Direct callback use of file-backed `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `ResamplingAudioSource`, or any custom source remains rejected.

## Consequences

- User-selected sources can now become prepared runtime sources, but not audible playback by default.
- File I/O, reader creation, full decode, buffer allocation, and source construction stay outside the callback.
- Source replacement and destruction are quiesced by detaching the callback before pointer mutation.
- `PlaybackEngine` still publishes silence while stopped, missing, blocked, or oversized.
- Sample-rate mismatch remains visible as not bit-perfect; no SRC is added.

## Reuse Decision Summary

- Exact problem: connect validated user sources to the existing 1:1 and mono render paths without callback file I/O or lifetime races.
- Existing project pattern: reuse `PlaybackPreparation`, `PlaybackEngine`, and request-id background preparation.
- JUCE primitives: `AudioFormatManager`/`AudioFormatReader` outside callback, `AudioBuffer<float>` decoded storage, `MemoryAudioSource` callback pull.
- External libraries: none.
- License: existing JUCE dependency only, AGPL-3.0/commercial per local index.
- Callback safety: callback sees only `PlaybackEngine` pulling a decoded memory source after quiesced handoff.
- Outside callback preparation: validation, reader creation, full decode, buffer allocation, memory-source construction, source install, active-output count update, and stop state.
- Forbidden in callback: file I/O, reader calls, source construction/destruction, locks, waits, allocation, logging, UI calls, parser work, device enumeration, and status formatting.
- Tests and guardrails: runtime handoff decode tests in `PlaybackPreparationTest`, playback engine routing tests, realtime guardrail, Debug and Release builds.
