# ADR 0019: Playback State Graph Contract

Date: 2026-06-15

## Status

Accepted

## Context

Wave Relay now has runtime playback preparation, transport controls, seek/progress
display, explicit output modes, and bit-perfect status. Those surfaces were
introduced through separate guarded milestones. Future playback work needs one
canonical state contract so later source lifecycle, transport, output mode,
playlist, seek, and status-label changes do not drift into scattered booleans or
agent-invented behavior.

The received playback state graph captures the intended UI/background state
model. It explicitly is not a realtime callback state machine and must not
justify parser, decoder, transport, SRC, or source-lifetime work inside the
callback.

## Decision

`docs/rt/playback_state_graph.md` is the canonical human-readable playback state
graph. `docs/rt/playback_state_graph_contract.yaml` is the compact
machine-readable companion for stable states, transient states, events, guards,
allowed transitions, rejected transitions, and required context fields.

Any task touching playback state, transport controls, source lifecycle, output
mode, playlist navigation, seek behavior, or playback/status labels must include
a Playback State Graph Compliance Note. The note must say whether the change
conforms to the graph, whether the YAML contract and tests were updated, and
why no callback behavior was introduced.

Future deviations from the graph require updating the Markdown graph, YAML
contract, validation guardrail, tests, registry, and a later superseding ADR
when the decision is significant.

## Reuse Decision

- Exact problem: adopt the playback state graph as a project contract for
  UI/background playback state, not callback behavior.
- Existing project pattern: `PlaybackPreparation`, `PlaybackStatusModel`,
  `PlaybackEngine` outside-callback setters, request-id preparation, quiesced
  seek/reset, and existing docs/ADR/registry guardrails.
- JUCE classes/patterns searched: `AudioTransportSource`,
  `AudioFormatReaderSource`, `AudioFormatManager`, `BufferingAudioSource`,
  `TimeSliceThread`, `PositionableAudioSource`, `MemoryAudioSource`,
  `SmoothedValue`, `AudioBuffer`, `FloatVectorOperations`, and callback
  lifecycle methods.
- Local/shared index terms searched: `Decision: use`, `Decision: study`,
  `Decision: manual-review`, `Decision: avoid`, `Search keys`, `JUCE`, `SPSC`,
  `seqlock`, `lock-free`, `latest value`, `VU`, `PPM`, `LUFS`, `R128`,
  `BS.1770`, `true peak`, `dBTP`, `SRC`, `resampler`, `FFT`, `spatial`,
  `VBAP`, `DBAP`, `MBAP`, `SOFA`, `HRTF`, and `CoreAudio`.
- Preferred implementation: documentation-first graph contract plus a validation
  guardrail. No new audio transport, parser, decoder, SRC, queue, or callback
  state implementation is introduced in this slice.
- License: existing JUCE dependency only; no new dependency.
- Real-time safety: no new callback-reachable code. The graph governs
  UI/background state and display policy only.
- Prepared outside callback: source selection, validation, playlist/m3u parsing,
  metadata, decode/preparation, request cancellation, source replacement,
  seek/reset, output-mode selection, warning formatting, and proof labels.
- Forbidden inside callback: parser work, file I/O, source construction or
  destruction, source seek/reset, SRC setup, device enumeration, warning
  formatting, UI calls, logging, allocation, locks, waits, thread joins,
  networking, and report generation.
- Tests and guardrails: `scripts/check_playback_state_graph_contract.py`,
  `scripts/run_tests.sh`, `scripts/check_rt_audio.sh`, Debug build, and Release
  build.

## Consequences

Playback/source/output UI state now has a canonical contract before future code
extends it. Rejected transitions are explicit negative requirements, including
play with no source, seek without a prepared source, source replacement without
quiescence, bit-perfect true in mono or non-unity-volume modes, insufficient
1:1 outputs, and playlist parsing in the callback.

The graph does not add product playback behavior. Any future reducer or
statechart must be UI/background-owned and must ask the contract whether an
event is allowed before calling existing safe runtime paths.
