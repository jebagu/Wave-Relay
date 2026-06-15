# ADR 0014: Prepared Memory Source Handoff Audit

Status: accepted

Date: 2026-06-15

## Context

Milestone U3 required an explicit audit before any user-selected source can become callback-reachable. The candidate JUCE chain had to evaluate `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`, but evaluation is not approval.

The existing `PlaybackEngine` callback path pulls a `juce::PositionableAudioSource` into preallocated scratch and then performs bounded 1:1 or mono routing. That engine is safe only when the source object itself is callback-safe and its lifetime cannot change while the callback is rendering.

## Decision

Approve only this callback-reachable source handoff for the next runtime playback milestone:

1. Validate and decode the selected source outside the audio callback.
2. Store decoded PCM in a `juce::AudioBuffer<float>` owned outside the callback.
3. Expose that immutable decoded buffer through `juce::MemoryAudioSource`.
4. Quiesce the audio callback before `PlaybackEngine::setPreparedSource`, `clearPreparedSource`, source destruction, reset, or seek position changes.
5. Keep sample-rate mismatch visible as not-bit-perfect status. Do not add hidden SRC.

Reject direct callback pulls from file-backed `AudioFormatReaderSource`, `AudioTransportSource`, and `BufferingAudioSource` for this release path.

## Evidence

- `AudioFormatReaderSource::getNextAudioBlock` calls `AudioFormatReader::read`, so a file-backed reader can perform file I/O in the callback.
- `AudioTransportSource::getNextAudioBlock` takes `callbackLock`, and transport operations also use the same lock.
- `BufferingAudioSource::getNextAudioBlock` queries buffer validity under `bufferRangeLock` and copies under `callbackLock`.
- `TimeSliceThread` is suitable for background read-ahead, but it does not remove the locks from the callback side of `BufferingAudioSource`.
- `MemoryAudioSource::getNextAudioBlock` copies from an already-owned memory buffer and clears unavailable regions.

## Consequences

- U4 may implement runtime playback only through the decoded-memory handoff above.
- U4 must not pass `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `ResamplingAudioSource`, or any file-backed custom source to `PlaybackEngine`.
- U4 must add explicit quiesced callback handoff before source replacement.
- U5 seek must either quiesce the callback before `setNextReadPosition` or prepare a replacement source position outside the callback.
- This decision avoids a custom decoder, transport, ring buffer, lock-free queue, or CoreAudio backend.

## Reuse Decision Summary

- Exact problem: allow a validated user source to become callback-reachable without file I/O, locks, waits, allocation, logging, UI calls, or lifetime races.
- Existing project pattern: `PlaybackEngine` already pulls bounded `PositionableAudioSource` instances into preallocated scratch, but current app source handoff is not wired for user playback.
- JUCE primitives: use `AudioFormatManager`/`AudioFormatReader` outside callback for decode, and `MemoryAudioSource` for callback pull.
- Rejected JUCE callback primitives: `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread` as direct callback approval.
- Local index: JUCE is the existing project dependency; CoreAudio callback constraints are study guidance; no new external library is added.
- License: existing JUCE dependency only, AGPL-3.0/commercial per local index.
- Callback safety: accepted only for predecoded memory source plus quiesced lifetime handoff.
- Outside callback preparation: validation, reader creation, decode, buffer allocation, `MemoryAudioSource` construction, source swap, reset, seek, and destruction.
- Forbidden in callback: file I/O, reader calls, transport locks, buffering locks, source allocation/destruction, seek mutation, status formatting, logging, waits, and UI calls.
- Tests and guardrails: `PlaybackPreparationTest`, realtime guardrail, Debug build.
