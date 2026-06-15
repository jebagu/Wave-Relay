# Transport UI Use Cases And Control Description

This document lists the behavior the Playback State Machine Graph should cover.

## User-Facing Controls

### Source Controls

- Open single WAV-family file.
- Open deterministic multi-mono folder.
- Open file package.
- Import playlist.
- Import m3u playlist.
- Replace current source.
- Clear source.
- Retry invalid source.
- Cancel source selection/preparation if long-running.

### Transport Controls

- Play.
- Pause.
- Stop.
- Seek slider drag.
- Seek to absolute position.
- Seek back by fixed step.
- Seek forward by fixed step.
- Previous item.
- Next item.
- Go back through navigation history.
- Go forward through navigation history.
- Restart after source ended.

### Output And Monitoring Controls

- Select `1:1 discrete`.
- Select `Mono downmix`.
- Change master volume.
- Reset master volume to unity.
- Select or reconfigure output device in future UI.

### Inspection Controls

- Toggle or expand metadata tray.
- View source validation details.
- View warnings.
- View report/proof labels.
- View channel mapping summary.
- View meters.

## Stable States

Recommended stable states:

- `NoSource`: nothing selected.
- `InvalidSource`: selected source failed validation.
- `ReadyStopped`: valid prepared source, not playing, position at start or stopped position.
- `Playing`: source is playing.
- `Paused`: play intent cleared, position preserved.
- `Ended`: source reached end, play intent cleared.
- `Blocked`: graph has a prepared source but playback cannot proceed because of a guard such as insufficient active outputs.

## Transient States

Recommended transient states:

- `SelectingSource`: file/folder/package/playlist chooser active.
- `ValidatingSource`: selected source is being checked.
- `PreparingSource`: decoding/preparing source outside callback.
- `Seeking`: seek command in flight; runtime implementation must quiesce before source-position mutation.
- `SwitchingItem`: next/previous item or playlist item switch in flight.
- `ChangingOutputMode`: output mode change being applied outside callback.
- `ChangingVolume`: master volume target changing.
- `CancellingPreparation`: current background source preparation is being cancelled or made stale.

## Source Lifecycle Use Cases

### Open Valid Single File

1. User chooses Open File.
2. Graph enters `SelectingSource`.
3. User picks a WAV-family file.
4. Graph enters `ValidatingSource`.
5. If valid, graph enters `PreparingSource`.
6. If preparation succeeds, graph enters `ReadyStopped`.
7. User presses Play.
8. Graph enters `Playing`.

### Open Invalid Single File

1. User chooses Open File.
2. Source validation fails.
3. Graph enters `InvalidSource`.
4. Transport controls are disabled or reject Play.
5. User can choose another source or clear source.

### Open Multi-Mono Folder

1. User chooses Open Folder.
2. Folder scan and validation must happen outside callback.
3. Valid folder requires deterministic contiguous channel tokens from `CH001`.
4. Graph enters `PreparingSource`, then `ReadyStopped`.
5. If current output cannot support 1:1 width, graph may show `ReadyStopped` with warning or `Blocked` when Play is requested in `1:1 discrete`.

### Replace Source While Playing

1. User chooses a new source while playing.
2. Graph should request stop/quiesce before source lifetime replacement.
3. Current playback is stopped.
4. Old source is detached/cleared outside callback.
5. New source validates/prepares.
6. Graph enters `ReadyStopped`, not automatic `Playing`, unless product explicitly chooses resume behavior later.

### Cancel/Stale Preparation

1. User chooses source A.
2. Preparation starts.
3. User chooses source B before A completes.
4. A completion is stale and ignored.
5. B controls the graph.

## Transport Use Cases

### Play From Ready

Guard: prepared source exists and output policy allows playback.

Action:

- In runtime implementation, set play intent outside callback.
- Graph enters `Playing`.

### Play From Ended

Expected behavior:

- Seek/reset to beginning outside callback, then enter `Playing`, or model a transient `Seeking`/`Restarting` state before `Playing`.

### Pause

Guard: current state is `Playing`.

Action:

- Clear play intent.
- Preserve source position.
- Graph enters `Paused`.

### Stop

Guard: prepared source exists.

Action:

- Clear play intent.
- Reset position to 0 outside callback.
- Graph enters `ReadyStopped` or `StoppedAtStart`.

### Seek While Playing

1. User drags seek slider.
2. UI can temporarily suspend auto-follow.
3. On drag end, graph enters `Seeking`.
4. Runtime quiesces before source read-position mutation.
5. Graph returns to `Playing`.

### Seek While Paused

Same as seeking while playing, except graph returns to `Paused`, not `Playing`.

### Seek Back/Forward

Expected behavior:

- Treat as seek by a relative step.
- Clamp to 0 and source length.
- Return to prior stable state.

### Previous/Next Item

Guard examples:

- `hasPreviousItem`
- `hasNextItem`

Expected behavior:

- Enter `SwitchingItem`.
- Stop/quiesce current source if needed.
- Prepare selected item outside callback.
- Return to `Playing` only if the user was playing before the command; return to `Paused` or `ReadyStopped` if that was the prior stable state.

### Go Back/Forward

Use this when the product wants navigation history distinct from playlist previous/next.

Examples:

- Go back to the last selected source/package item.
- Go forward to the item that was ahead in navigation history.

The graph should not confuse browser-style history with previous/next playlist item unless product explicitly chooses that behavior.

## Output Mode Use Cases

### Select 1:1 Discrete

Expected behavior:

- Default production-preserving mode.
- If active outputs are sufficient, allow playback.
- If insufficient, block or warn clearly.
- Remains the only candidate for bit-perfect playback.

### Select Mono Downmix

Expected behavior:

- Allow local monitor playback on ordinary stereo/built-in output.
- Mark not bit-perfect.
- Output channel 1 only.
- No stereo output.
- No normalization.
- No bass management.
- No physical speaker proof.

### Change Output Mode While Playing

Expected graph behavior:

- Enter `ChangingOutputMode`.
- Apply mode outside callback.
- Return to prior stable state if safe.
- If output capacity becomes insufficient in 1:1 mode, enter `Blocked` or show blocked warning.

## Volume Use Cases

### Change Volume While Playing

Expected behavior:

- Enter `ChangingVolume` or model as an action that does not change transport state.
- Apply target outside callback.
- Return to `Playing`.
- Mark not bit-perfect if volume is not unity.

### Change Volume While Paused

Expected behavior:

- Do not start playback.
- Return to `Paused`.

### Reset Volume To Unity

Expected behavior:

- Restore unity volume.
- Bit-perfect may become true only if all other bit-perfect conditions are also true.

## Blocked And Warning Use Cases

### Insufficient Active Outputs

Example:

- 32-channel source in `1:1 discrete` mode on 2-channel device.

Expected behavior:

- Graph shows blocked/not-bit-perfect.
- UI points to `Mono downmix` for local monitoring.
- Do not silently switch modes.

### Sample-Rate Mismatch

Expected behavior:

- If approved SRC is unavailable, graph should show SRC required/unavailable and not-bit-perfect.
- Do not invent hidden SRC.

### Missing Prepared Source

Expected behavior:

- Play/Seek/Stop commands reject or no-op with clear message.

### Source End

Expected behavior:

- Enter `Ended`.
- Clear play intent.
- Meters return to silence.
- Play from ended should restart from beginning through a safe seek/reset path.
