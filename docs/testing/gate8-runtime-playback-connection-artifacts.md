# Gate 8 Runtime Playback Connection Artifacts

Date: 2026-06-15

## Scope

Milestone U4 connects completed source preparation to the existing `PlaybackEngine` render paths using the U3-approved decoded-memory handoff. It does not add transport controls, so installed sources start stopped and silent.

## 1:1 Identity Basis

- `PlaybackEngineOneToOneTest` proves a 32-channel prepared source maps CH001-CH032 to output channels 1-32.
- U4 adds decoded-memory source preparation for interleaved files and multi-mono folders before future audible playback.
- Channels above CH032 remain ignored in 1:1 mode by `PlaybackEngine`.

## Above-32 Handling

- `PlaybackEngineOneToOneTest` proves source channel 33 does not reach output channel 33 in 1:1 mode.
- `PlaybackEngineMonoDownmixTest` proves mono downmix includes source channels above CH032.
- `PlaybackPreparationTest` proves valid multi-mono folders decode into a 32-channel in-memory source.

## Insufficient Output Block Proof

- `PlaybackEngineOneToOneTest` proves insufficient active output capacity blocks source pulls and outputs silence.
- U4 passes the current active output count into `PlaybackEngine::setPreparedSource` at quiesced install time.

## Stopped/Silent Proof

- U4 calls `PlaybackEngine::stopOutsideCallback` after installing a runtime source.
- No play command exists until U5.
- Existing meter and status paths continue to report silence while stopped.

## Callback-Safety Status

- Callback-reachable source type: `juce::MemoryAudioSource`.
- File-backed reader/transport/buffering sources: rejected for callback pulls.
- File I/O, reader creation, decode, allocation, source construction, source replacement, and source destruction happen outside callback.
- Source install clears the old source while the callback is detached, then reattaches the JUCE callback.

## U5 Entry Conditions

- Add transport controls without mutating source position while the callback is active.
- Seek must use a quiesced handoff or a replacement prepared source position.
- Preserve the decoded-memory-only callback source rule.
