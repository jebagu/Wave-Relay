# ADR 0020: Partial 1:1 Playback On Available Outputs

Date: 2026-06-15

## Status

Accepted

## Context

ADR 0017 treated a 32-channel source on a stereo output device as blocked in
`1:1 discrete` mode. That made local playback appear broken even though the
expected operator behavior is simpler: source channel N should map to output
channel N for every active output channel that exists.

## Decision

`1:1 discrete` playback is playable when at least one active output channel is
available. If the source is wider than the active output width, Wave Relay plays
the matching channel prefix only, for example CH001 -> output 1 and CH002 ->
output 2 on a stereo device. Source channels without matching active outputs are
unaudible; they are not downmixed, remapped, normalized, or routed elsewhere.

Partial `1:1 discrete` is not bit-perfect and is not full-width production
proof. The UI reports `1:1 partial output - not bit-perfect` and names the
audible channel range plus the remaining routed source channels that have no
active output. `Mono downmix` remains an explicit monitor-only mode.

`BlockedNoOutputDevice` remains the correct state when Core Audio exposes no
current usable output device. `BlockedInsufficientOutputs` is retained only for
cases where the selected output mode cannot produce any active output channel.

## Reuse Decision

- Existing project pattern: reuse `PlaybackEngine`, decoded `MemoryAudioSource`
  handoff, UI-side `PlaybackStatusModel`, and fixture-driven workflow tests.
- JUCE classes/patterns: `juce::PositionableAudioSource`,
  `juce::MemoryAudioSource`, `juce::AudioBuffer<float>`, and existing callback
  lifecycle.
- Local index searches: `Decision: use`, `Decision: study`,
  `Decision: manual-review`, `Decision: avoid`, `AudioTransportSource`,
  `AudioFormatReaderSource`, `MemoryAudioSource`, `SmoothedValue`,
  `AudioBuffer`, `FloatVectorOperations`, `CoreAudio`, `SRC`, `resampler`,
  `telemetry`, and `logging`.
- License: existing JUCE dependency only; no new dependency.
- Real-time safety: the callback still performs bounded clearing, source pull
  from an already-prepared decoded-memory source, bounded channel copies,
  scalar gain, and meter publication only.
- Prepared outside callback: source selection, validation, decode,
  `MemoryAudioSource` construction, source replacement, seek/reset, output-mode
  selection, device facts, status text, and warning formatting.
- Forbidden inside callback: allocation, logging, file I/O, parsing, locks,
  waits, UI calls, device enumeration, source mutation, SRC setup, transport
  construction, and routing policy formatting.

## Consequences

- Stereo hardware can play multichannel material in `1:1 discrete` without
  requiring a switch to mono downmix.
- Full-width 32-channel proof remains separate from playable partial output.
- Existing tests that previously expected `BlockedInsufficientOutputs` for
  partial 1:1 must now expect `Playing` or `ReadyStopped`.
