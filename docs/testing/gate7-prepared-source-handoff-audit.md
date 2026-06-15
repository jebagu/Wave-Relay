# Gate 7 Prepared Source Handoff Audit

Date: 2026-06-15

## Preparation State Transition Table

| State | Owner | Callback reachability | Runtime behavior |
| --- | --- | --- | --- |
| `idle` | UI | none | No selected source. |
| `preparing` | background preparation path | none | Validate/decode-prep work is outside callback. |
| `completed` | message thread applies current result | none until U4 | Source facts are valid and eligible for decoded-memory handoff. |
| `failed` | message thread | none | Playback remains unavailable and silent. |
| `cancelled` | UI/background request-id owner | none | Older source result is ignored. |
| `stale` | background worker before UI publication | none | Replaced result is dropped. |

## Callback Ownership Summary

- Accepted callback source type: `juce::MemoryAudioSource` backed by a fully decoded `juce::AudioBuffer<float>`.
- Rejected callback source types: file-backed `juce::AudioFormatReaderSource`, `juce::AudioTransportSource`, `juce::BufferingAudioSource`, and `juce::ResamplingAudioSource`.
- Source replacement: must quiesce the audio callback before changing the pointer owned by `PlaybackEngine`.
- Seek/reset: must quiesce before mutating `MemoryAudioSource` read position, or prepare a replacement source outside callback.
- Lifetime: decoded buffer, memory source, and `PlaybackEngine` pointer target must outlive every callback render that can observe them.

## Underrun Behavior Report

- Decoded-memory playback has no read-ahead underrun lane.
- End-of-source or unavailable source data clears to silence through `MemoryAudioSource` and existing `PlaybackEngine` stopped/missing/blocked paths.
- Invalid, missing, stopped, insufficient-output, oversized-block, or blocked states publish silence and visible status.

## ADR

- `docs/rt/adr/0014-prepared-memory-source-handoff-audit.md`

## U4 Entry Conditions

- Build the decoded buffer and `MemoryAudioSource` owner outside the callback.
- Add an explicit quiesced handoff before calling `PlaybackEngine::setPreparedSource`.
- Prove no file-backed JUCE source is passed to `PlaybackEngine`.
- Keep sample-rate mismatch visible and do not add hidden SRC.
