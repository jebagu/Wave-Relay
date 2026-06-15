# Wave Relay PRD For Playback Graph Design

## Product

Wave Relay is a macOS JUCE utility for professional multichannel WAV-family playback. It is intended to support production-oriented playback through Core Audio devices, with clear truth labels around routing, bit-perfect status, mono monitoring, and proof boundaries.

The graph design should describe how users move through source selection, source preparation, transport control, output-mode changes, monitoring, warnings, and playlist/package workflows.

## Primary User Outcome

A user should be able to:

1. Choose audio content.
2. Understand whether the source is valid and prepared.
3. Play, pause, stop, seek, and navigate between items.
4. Choose between production-preserving `1:1 discrete` output and local `Mono downmix` monitoring.
5. See accurate warnings when playback is blocked, not bit-perfect, source/device rates mismatch, output capacity is insufficient, or proof has not been established.
6. Replace sources without undefined transport behavior.
7. Use future playlists, m3u playlists, and file packages without those concepts leaking into the audio callback.

## Source Types

The graph should support at least these source kinds:

- No source.
- Single interleaved WAV-family file.
- Deterministic multi-mono folder.
- File package.
- Playlist.
- m3u playlist.

For deterministic multi-mono folders:

- Files may contain exactly one unambiguous `CH###` token in the filename stem.
- Channel order must be deterministic and contiguous from `CH001`.
- Duplicate, missing, ambiguous, non-mono, mismatched-length, mismatched-rate, and mismatched-depth files are invalid.

## Transport Controls

Required controls and concepts:

- Play.
- Pause.
- Stop.
- Seek to target.
- Seek back by a small step.
- Seek forward by a small step.
- Previous item.
- Next item.
- Go back.
- Go forward.
- Source replacement.
- Restart from ended state.
- Reset to beginning on Stop.
- Preserve current position on Pause.

## Output And Monitoring

Required output modes:

- `1:1 discrete`: default mode, maps source channels 1 through 32 to output channels 1 through 32 when output capacity is sufficient.
- `Mono downmix`: local monitor mode, sums finite readable source channels to output channel 1 only.

Important behavior:

- `1:1 discrete` is production-preserving and should block when active output capacity is insufficient.
- `Mono downmix` is never bit-perfect.
- `Mono downmix` must not be described as stereo, normalized, bass-managed, or production speaker proof.
- Source channels above CH032 may contribute to mono monitoring when readable, but must not route to 1:1 program outputs above CH032.

## Volume

The graph should include master volume changes. It should make clear that:

- Unity volume can be bit-perfect if other bit-perfect conditions are also true.
- Non-unity volume makes playback not bit-perfect.
- Volume changes are not source replacement and should not reset transport state.

## Device And Capacity State

The graph should model or reference these device-dependent conditions:

- No output device.
- Current output device visible.
- Active output channel count.
- Active outputs insufficient for 1:1 source width.
- Device sample rate.
- Source sample rate.
- SRC required.
- Approved SRC active or unavailable.

Do not invent an SRC path. If sample rates differ and no approved SRC is active, graph the condition as blocked/not-bit-perfect according to product policy.

## Proof Boundaries

The graph may expose proof labels but must not overstate them:

- App meter movement is not physical speaker proof.
- Core Audio device visibility is not Dante route proof.
- BlackHole visibility is not physical speaker proof.
- DVS visibility is not Dante route proof.
- Dante/Sonic Sphere proof requires separate human/hardware evidence.

## Current Runtime Architecture Context

The current safe runtime path is:

- Source selection, validation, decoding, metadata parsing, and image/path work happen outside the audio callback.
- The callback may pull only from the audited decoded `juce::MemoryAudioSource` handoff.
- Play/Pause use outside-callback atomic intent.
- Stop and Seek detach/quiesce before mutating source read position.
- Output-mode changes are outside-callback.
- UI formatting and graph logic are outside-callback.

The graph should align with that architecture.
