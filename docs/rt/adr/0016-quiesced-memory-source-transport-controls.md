# ADR 0016: Quiesced Memory Source Transport Controls

Status: accepted

Date: 2026-06-15

## Context

Milestone U5 adds Play, Pause, Stop, and Seek for the U4 runtime source. ADR 0014 accepted only decoded `juce::MemoryAudioSource` as the user-source callback shape and required source replacement, destruction, reset, and seek position changes to happen while the callback is quiesced.

## Decision

Wave Relay transport controls use the existing decoded-memory source path:

1. Play updates `PlaybackEngine` atomic play intent outside the callback.
2. Pause clears atomic play intent outside the callback and preserves the current source read position.
3. Stop clears play intent, detaches the audio callback, resets the `juce::MemoryAudioSource` read position to sample 0, and reattaches the callback.
4. Seek detaches the audio callback, calls `PositionableAudioSource::setNextReadPosition` on the installed memory source through `PlaybackEngine::requestSeekOutsideCallback`, and reattaches the callback.
5. Source replacement still clears the previous source while the callback is detached and leaves the replacement stopped.

`AudioTransportSource` remains rejected for callback-reachable playback because ADR 0014 found its callback lock path unsuitable for this release handoff.

## Consequences

- Transport controls can start audible playback from the decoded-memory runtime source without adding file-backed callback reads.
- UI status can poll transport intent/status without reading callback-mutated non-atomic transport state.
- Pause and stopped paths publish silence and do not advance the source.
- Stop and Seek avoid source read-position mutation while the callback is active.
- ADR 0018 supersedes the original command-only seek slider with a progress-following seek UI backed by callback-published atomics.

## Reuse Decision Summary

- Exact problem: add play/pause/stop/seek for a prepared user source without a custom transport or callback source mutation.
- Existing project pattern: reuse `PlaybackEngine`, U4 decoded `MemoryAudioSource` install, and quiesced handoff.
- JUCE primitives: `juce::MemoryAudioSource`, `juce::PositionableAudioSource::setNextReadPosition`, JUCE buttons/sliders.
- External libraries: none.
- License: existing JUCE dependency only, AGPL-3.0/commercial per local index.
- Callback safety: callback reads atomic play intent/status and pulls only from the decoded memory source; source read-position mutation happens with callback detached.
- Outside callback preparation: Play/Pause commands, Stop+reset, Seek, source replacement, and source destruction.
- Forbidden in callback: transport/source construction, file I/O, seek/reset mutation, UI calls, logging, allocation, locks, waits, and status formatting.
- Tests and guardrails: transport state, seek, replacement-while-playing, stop-to-silence coverage in `PlaybackEngineOneToOneTest`, realtime guardrail, and Debug build.
