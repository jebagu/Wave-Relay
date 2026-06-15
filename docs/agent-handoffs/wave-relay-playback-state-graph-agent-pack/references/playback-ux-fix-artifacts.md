# Playback UX Fix Artifacts

Date: 2026-06-15

## Scope

This artifact covers the user-reported playback UX failures after U6:

- flexible multi-mono `CH###` folder import
- visible playback progress
- drag-to-seek behavior
- explicit ended/blocked transport status

## Evidence

- Multi-mono validation accepts exactly one `CH###` token anywhere in each WAV-family filename stem.
- Validation still rejects ambiguous token names, duplicate channel numbers, missing/gapped channel sequences, non-mono files, and mismatched sample facts.
- `PlaybackEngine` publishes source length, current read position, and `ended` status through atomics.
- Stop resets through the existing outside-callback seek-to-zero path.
- UI timer polling updates seek progress and elapsed/total readout from engine state.
- User seek drag pauses auto-follow until drag end, then uses the existing quiesced seek path.

## Tests

- `tests/ui/SourceValidationTest.cpp`
- `tests/rt/PlaybackEngineOneToOneTest.cpp`
- `tests/rt/PlaybackEngineHeadlessAcceptanceTest.cpp`
- `tests/rt/PlaybackEngineHardeningTest.cpp`
- `tests/ui/PlaybackStatusModelTest.cpp`

## Manual Check

1. Open a single WAV, select `Mono downmix`, press Play, Pause, Seek, and Stop.
2. Confirm progress moves while playing, pauses while paused, resets on Stop, and jumps after drag-seek.
3. Open a folder containing files named like `mix_CH001_take.wav`, `Room_CH002.wav`, etc.
4. Confirm the folder validates, prepares, and plays in Mono downmix.
5. Confirm `1:1 discrete` still reports blocked when active outputs are insufficient.

This remains local monitor evidence only. It is not Dante routing proof or physical Sonic Sphere speaker proof.
