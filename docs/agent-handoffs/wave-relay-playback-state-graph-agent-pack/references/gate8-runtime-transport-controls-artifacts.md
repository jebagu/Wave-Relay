# Gate 8 Runtime Transport Controls Artifacts

Date: 2026-06-15

## Scope

Milestone U5 adds Play, Pause, Stop, and Seek controls for the already-installed decoded-memory runtime source. This artifact covers start/stop/seek stress and lifetime evidence for Gate 8.

## Evidence

- Play starts callback pulls only after a prepared decoded-memory source is installed.
- Pause clears play intent, renders silence, and preserves source position.
- Stop clears play intent, renders silence, and resets source position to sample 0 while the callback is detached.
- Seek mutates `PositionableAudioSource` read position only while the callback is detached.
- Source replacement while playing clears the old prepared source, leaves the replacement stopped, and outputs silence until Play is requested again.
- Seek without a prepared source is rejected.

## Automated Coverage

- `tests/rt/PlaybackEngineOneToOneTest.cpp`
  - prepared transport begins stopped
  - play publishes playing status
  - pause/stop clears play request and renders silence
  - seek resumes from the requested source position
  - replacement while playing leaves transport stopped
  - seek without source fails
- Existing playback engine mono, volume, hardening, and meter tests remain in the full test suite.

## Callback Safety

- No file I/O, reader construction, parser work, UI calls, locks, waits, logging, or allocation were added to `getNextAudioBlock`.
- `AudioTransportSource`, `AudioFormatReaderSource`, and `BufferingAudioSource` remain rejected for callback-reachable user playback.
- The callback sees only `PlaybackEngine` and decoded `juce::MemoryAudioSource` through the previously accepted handoff.

## Open Manual Checks

- Open a valid source, press Play, Pause, Stop, and Seek.
- Confirm meters move only while playing and return to silence on Pause/Stop.
- Confirm Stop resets to the beginning before the next Play.
- Confirm the UI remains responsive during transport commands.
