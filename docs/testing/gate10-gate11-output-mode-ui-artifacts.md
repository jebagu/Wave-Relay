# Gate 10 / Gate 11 Output Mode UI Artifacts

Date: 2026-06-15

## Scope

Milestone U6 adds an explicit output-mode UI switch for the existing prepared-source playback engine.

## Evidence

- `1:1 discrete` remains the default product posture.
- `Mono downmix` is selectable from the Playback Truth panel and is labeled as monitor-only by the playback status model.
- A 32-channel source on a 2-channel active output is no longer reported as bit-perfect; it is reported as `1:1 partial output - not bit-perfect`.
- Partial 1:1 status explains that CH001-CH002 are audible on stereo output and remaining routed source channels have no active output on that device.
- Mono downmix status says the rule directly: finite source channels are summed to output 1 only, with no stereo output, no normalization, and no speaker proof.
- Program and mono meters remain formatted together by `MeterDisplayModel` regardless of output mode.

## Tests

- `tests/ui/PlaybackStatusModelTest.cpp`
- `tests/ui/MeterDisplayModelTest.cpp`
- `tests/rt/PlaybackEngineMonoDownmixTest.cpp`
- `tests/rt/PlaybackEngineHeadlessAcceptanceTest.cpp`

## Realtime Guardrail

Output-mode selection calls `PlaybackEngine::setOutputModeOutsideCallback` from the UI thread. The audio callback only uses the existing bounded `PlaybackEngine` 1:1 or mono branch and does not call UI code, allocate, lock, perform file I/O, or perform SRC.

## Manual Check

Open a multichannel source on a stereo device:

1. Leave `1:1 discrete` selected and press Play.
2. Confirm playback starts and the status explains partial 1:1 output instead of claiming bit-perfect playback.
3. Select `Mono downmix`.
4. Press Play and confirm local audible monitor output is expected from output channel 1 only.

This is local monitor evidence only. It is not Dante routing proof or physical Sonic Sphere speaker proof.
