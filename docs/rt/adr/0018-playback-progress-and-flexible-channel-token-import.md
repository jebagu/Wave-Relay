# ADR 0018: Playback Progress And Flexible Channel-Token Import

Date: 2026-06-15

## Status

Accepted

## Context

Runtime playback exposed Play, Pause, Stop, Seek, and explicit output modes, but user testing showed two UX failures:

- Multi-mono folders using common names such as `mix_CH001_take.wav` were rejected because validation required the whole filename stem to be exactly `CH###`.
- Seek was command-only and did not display callback progress, so transport appeared stuck at zero or broken after playback started or reached the source end.

## Decision

Multi-mono validation now accepts exactly one unambiguous `CH###` token anywhere in each WAV-family filename stem, case-insensitive. Channel order remains deterministic and contiguous from `CH001`; duplicate, missing, ambiguous, non-mono, mismatched-length, mismatched-rate, and mismatched-depth files remain invalid.

`PlaybackEngine` publishes fixed atomic playback progress and source length. The callback may advance the atomic progress counter and publish `ended` status. Source seek/reset, source lifetime, UI readout formatting, and slider mutation stay outside the callback.

The seek slider is now a progress control. Timer polling updates the slider/readout while playback runs, drag temporarily suspends auto-follow, and drag end performs the existing quiesced seek.

## Reuse Decision

- Existing project pattern: decoded `juce::MemoryAudioSource` handoff, `PlaybackEngine`, timer-polled UI snapshots, and quiesced seek/reset.
- JUCE classes/patterns: `PositionableAudioSource::setNextReadPosition`, `PositionableAudioSource::getTotalLength`, `juce::Slider`, `juce::TextButton`, and JUCE `AudioSource` callback lifecycle.
- Search terms: `CH###`, `MemoryAudioSource`, `PositionableAudioSource`, `setNextReadPosition`, `getNextReadPosition`, `getTotalLength`, `AudioTransportSource`, `BufferingAudioSource`, `TimeSliceThread`, `transport progress`, `ended`, `seek`, `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`.
- License: existing JUCE dependency only.
- Real-time safety: callback writes fixed atomics for progress/status and performs bounded rendering only.
- Forbidden in callback: UI calls, string formatting, source replacement, source seek/reset, file I/O, SRC, hidden normalization, stereo downmix, device reconfiguration, locks, allocation, logging, parser work, networking, and blocking waits.

## Consequences

Users can import common deterministic multi-mono file names containing `CH###`, monitor playback progress, see ended/blocked transport states, and drag the seek slider without fighting timer updates.
