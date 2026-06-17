# Wave Relay Playback State Machine Graph

Canonical source: `docs/rt/playback_state_graph.md`. This compatibility copy is
kept for older references; new work must link to and update the canonical file.

Status: documentation/design artifact  
Scope: UI, background preparation, transport intent, warnings, proof labels, and implementation guidance  
Out of scope: application source code, custom transport, custom decoder, custom parser, custom SRC, callback file I/O, physical speaker proof automation

## 0. Invariants The Graph Must Preserve

The graph is an application state model. It is not the audio callback state machine.

The callback-facing runtime path remains conservative:

- Source selection, validation, playlist parsing, m3u parsing, package inspection, metadata parsing, image work, file I/O, decoding, source construction, and warning formatting happen outside the audio callback.
- The only approved user-source callback shape for this release path is a fully decoded `juce::MemoryAudioSource` or equivalent decoded-memory handoff already audited for callback reachability.
- Play and Pause update outside-callback atomic intent.
- Stop, Seek, source reset, source replacement, source destruction, item switching, and source lifetime mutation require callback quiescence before mutating read position or pointers.
- Output-mode selection happens outside the callback. The callback may only follow an already-owned mode branch.
- Master-volume target is configured outside the callback. The callback may read the target atomically and apply already-prepared smoothing.
- `1:1 discrete` is the default production-preserving mode and plays every source channel that has a matching active output channel.
- Partial `1:1 discrete` is playable but not full-width production proof.
- `Mono downmix` is monitor-only, output channel 1 only, not stereo, not normalized, not bass-managed, not bit-perfect, and not physical speaker proof.
- Bit-perfect is true only when all of these are true: prepared source, `1:1 discrete`, source rate equals device rate, no SRC active, unity volume, all routed source channels have active matching outputs, no audible modification, no inspection processing, and no ignored or remapped production path.
- App meters, Core Audio visibility, BlackHole visibility, and DVS visibility are evidence labels, not Dante route proof and not physical Sonic Sphere speaker proof.

## 1. Mermaid State Diagram

```mermaid
stateDiagram-v2
    [*] --> NoSource

    state "Source lifecycle" as SourceLifecycle {
        NoSource --> SelectingSource: OPEN_FILE_REQUESTED / OPEN_FOLDER_REQUESTED / OPEN_PACKAGE_REQUESTED / IMPORT_PLAYLIST_REQUESTED / IMPORT_M3U_REQUESTED
        NoSource --> NoSource: PLAY / SEEK / STOP / NEXT_ITEM / PREVIOUS_ITEM [reject, no prepared source]
        SelectingSource --> NoSource: SOURCE_SELECTION_CANCELLED
        SelectingSource --> ValidatingSource: SOURCE_SELECTED
        ValidatingSource --> InvalidSource: SOURCE_INVALID
        ValidatingSource --> PreparingSource: SOURCE_VALID
        PreparingSource --> ReadyStopped: PREPARE_COMPLETE [playbackPolicyAllows]
        PreparingSource --> BlockedSrcUnavailable: PREPARE_COMPLETE [sourceRate != deviceRate && !approvedSrcActive]
        PreparingSource --> BlockedNoOutputDevice: PREPARE_COMPLETE [!hasOutputDevice]
        PreparingSource --> InvalidSource: PREPARE_FAILED
        PreparingSource --> CancellingPreparation: CANCEL_PREPARATION / NEWER_SOURCE_REQUESTED
        CancellingPreparation --> Cancelled: CANCEL_CONFIRMED
        Cancelled --> NoSource: CLEAR_SOURCE
        Cancelled --> SelectingSource: OPEN_* / IMPORT_*
        PreparingSource --> StalePreparationIgnored: STALE_PREPARE_COMPLETE [requestId != activeRequestId]
        StalePreparationIgnored --> PreparingSource: CURRENT_PREPARATION_CONTINUES
        InvalidSource --> SelectingSource: RETRY / OPEN_* / IMPORT_*
        InvalidSource --> NoSource: CLEAR_SOURCE
    }

    state "Transport lifecycle" as TransportLifecycle {
        ReadyStopped --> Playing: PLAY [preparedSource && playbackPolicyAllows]
        ReadyStopped --> Seeking: SEEK_COMMITTED / SEEK_BACK / SEEK_FORWARD [seekTargetWithinSourceLength]
        ReadyStopped --> SwitchingItem: NEXT_ITEM / PREVIOUS_ITEM / GO_BACK / GO_FORWARD [targetItemExists]
        ReadyStopped --> ReadyStopped: STOP [position := 0]

        Playing --> Paused: PAUSE
        Playing --> ReadyStopped: STOP [quiesce, clear playIntent, reset position to 0]
        Playing --> Seeking: SEEK_COMMITTED / SEEK_BACK / SEEK_FORWARD [callbackQuiescedForSourceMutation]
        Playing --> SwitchingItem: NEXT_ITEM / PREVIOUS_ITEM / GO_BACK / GO_FORWARD [targetItemExists && callbackQuiescedForSourceMutation]
        Playing --> Ended: SOURCE_ENDED
        Playing --> BlockedSrcUnavailable: DEVICE_CHANGED [sourceRate != deviceRate && !approvedSrcActive]
        Playing --> BlockedNoOutputDevice: DEVICE_CHANGED [!hasOutputDevice]

        Paused --> Playing: PLAY [preparedSource && playbackPolicyAllows]
        Paused --> ReadyStopped: STOP [quiesce, reset position to 0]
        Paused --> Seeking: SEEK_COMMITTED / SEEK_BACK / SEEK_FORWARD [callbackQuiescedForSourceMutation]
        Paused --> SwitchingItem: NEXT_ITEM / PREVIOUS_ITEM / GO_BACK / GO_FORWARD [targetItemExists && callbackQuiescedForSourceMutation]

        Ended --> Seeking: PLAY [preparedSource && playbackPolicyAllows && seekTarget := 0]
        Ended --> ReadyStopped: STOP [position := 0]
        Ended --> SwitchingItem: NEXT_ITEM / GO_BACK / GO_FORWARD [targetItemExists]

        Seeking --> Playing: SEEK_COMPLETE [returnState == Playing && playbackPolicyAllows]
        Seeking --> Paused: SEEK_COMPLETE [returnState == Paused]
        Seeking --> ReadyStopped: SEEK_COMPLETE [returnState == ReadyStopped || returnState == Ended]
        Seeking --> BlockedSrcUnavailable: SEEK_COMPLETE [sourceRate != deviceRate && !approvedSrcActive]
        Seeking --> InvalidSource: SEEK_FAILED

        SwitchingItem --> PreparingSource: ITEM_SELECTED [selected item needs preparation]
        SwitchingItem --> Playing: ITEM_READY [returnState == Playing && playbackPolicyAllows]
        SwitchingItem --> Paused: ITEM_READY [returnState == Paused]
        SwitchingItem --> ReadyStopped: ITEM_READY [returnState == ReadyStopped || returnState == Ended]
        SwitchingItem --> BlockedInvalidPlaylistItem: ITEM_INVALID
        SwitchingItem --> InvalidSource: ITEM_PREPARE_FAILED [no playable fallback]
    }

    state "Output, volume, and device policy" as OutputPolicy {
        ReadyStopped --> ChangingOutputMode: SELECT_ONE_TO_ONE / SELECT_MONO_DOWNMIX
        Playing --> ChangingOutputMode: SELECT_ONE_TO_ONE / SELECT_MONO_DOWNMIX
        Paused --> ChangingOutputMode: SELECT_ONE_TO_ONE / SELECT_MONO_DOWNMIX
        Ended --> ChangingOutputMode: SELECT_ONE_TO_ONE / SELECT_MONO_DOWNMIX
        BlockedSrcUnavailable --> ChangingOutputMode: SELECT_ONE_TO_ONE / SELECT_MONO_DOWNMIX / DEVICE_CHANGED
        BlockedNoOutputDevice --> ChangingOutputMode: DEVICE_CHANGED

        ChangingOutputMode --> Playing: MODE_APPLIED [returnState == Playing && playbackPolicyAllows]
        ChangingOutputMode --> Paused: MODE_APPLIED [returnState == Paused && playbackPolicyAllows]
        ChangingOutputMode --> ReadyStopped: MODE_APPLIED [returnState == ReadyStopped || returnState == Ended]
        ChangingOutputMode --> BlockedSrcUnavailable: MODE_APPLIED [sourceRate != deviceRate && !approvedSrcActive]
        ChangingOutputMode --> BlockedNoOutputDevice: MODE_APPLIED [!hasOutputDevice]

        ReadyStopped --> ChangingVolume: SET_VOLUME / RESET_VOLUME_UNITY
        Playing --> ChangingVolume: SET_VOLUME / RESET_VOLUME_UNITY
        Paused --> ChangingVolume: SET_VOLUME / RESET_VOLUME_UNITY
        Ended --> ChangingVolume: SET_VOLUME / RESET_VOLUME_UNITY
        BlockedSrcUnavailable --> ChangingVolume: SET_VOLUME / RESET_VOLUME_UNITY
        ChangingVolume --> ReadyStopped: VOLUME_APPLIED [returnState == ReadyStopped || returnState == Ended]
        ChangingVolume --> Playing: VOLUME_APPLIED [returnState == Playing]
        ChangingVolume --> Paused: VOLUME_APPLIED [returnState == Paused]
        ChangingVolume --> BlockedSrcUnavailable: VOLUME_APPLIED [returnState == BlockedSrcUnavailable]
    }

    state "Replacement" as Replacement {
        ReadyStopped --> ReplacingSource: REPLACE_SOURCE_REQUESTED
        Playing --> ReplacingSource: REPLACE_SOURCE_REQUESTED [quiesce, clear playIntent]
        Paused --> ReplacingSource: REPLACE_SOURCE_REQUESTED [quiesce]
        Ended --> ReplacingSource: REPLACE_SOURCE_REQUESTED
        BlockedSrcUnavailable --> ReplacingSource: REPLACE_SOURCE_REQUESTED
        InvalidSource --> ReplacingSource: REPLACE_SOURCE_REQUESTED
        ReplacingSource --> SelectingSource: OLD_SOURCE_DETACHED
        ReplacingSource --> NoSource: CLEAR_SOURCE
    }
```

This diagram intentionally separates source preparation, transport intent, and output policy. A concrete implementation may keep those as one reducer, several reducers, or an explicit statechart, but tests should preserve the same guards.

## 2. Transition Table

The table uses these shorthand guards:

- `hasPreparedSource`: decoded-memory source is installed and lifetime-owned outside the callback.
- `playbackPolicyAllows`: `hasOutputDevice && sampleRatePolicyAllows && outputCapacityAllows`.
- `sampleRatePolicyAllows`: `sourceSampleRate == deviceSampleRate || approvedSrcActive`. If product later accepts a specific JUCE/Core Audio SRC path, that path must set `approvedSrcActive` and expose `SRC/not-bit-perfect`.
- `outputCapacityAllows`: for `1:1 discrete`, `activeOutputChannels >= 1`; for `Mono downmix`, `activeOutputChannels >= 1`.
- `fullWidthOneToOneAvailable`: `outputMode == OneToOneDiscrete && activeOutputChannels >= routedChannels`.
- `callbackQuiescedForSourceMutation`: callback detached or otherwise proven quiesced before source read position or lifetime mutation.
- `targetItemExists`: playlist, package, m3u, or navigation history has a valid target.
- `returnState`: stable transport state captured before a transient action.

| From state | Event or control | Guard | Action | To state | Notes and safety constraints |
|---|---|---|---|---|---|
| `NoSource` | `OPEN_FILE_REQUESTED` | user chooses Open File | launch chooser outside callback | `SelectingSource` | Single WAV-family path only. No file I/O in callback. |
| `NoSource` | `OPEN_FOLDER_REQUESTED` | user chooses Open Folder | launch folder chooser outside callback | `SelectingSource` | Multi-mono folder scan must run on UI/background side. |
| `NoSource` | `OPEN_PACKAGE_REQUESTED` | user chooses package | launch package chooser outside callback | `SelectingSource` | Future package inspection is outside callback. |
| `NoSource` | `IMPORT_PLAYLIST_REQUESTED` | user chooses playlist | launch playlist chooser outside callback | `SelectingSource` | Playlist parsing is outside callback. |
| `NoSource` | `IMPORT_M3U_REQUESTED` | user chooses m3u | launch m3u chooser outside callback | `SelectingSource` | M3U/M3U8 parsing is outside callback. |
| `SelectingSource` | `SOURCE_SELECTION_CANCELLED` | user cancels chooser | clear pending selection | `NoSource` | No runtime source mutation required if nothing installed. |
| `SelectingSource` | `SOURCE_SELECTED` | selection path exists | create source request with new `requestId` | `ValidatingSource` | Request ID invalidates stale completions. |
| `ValidatingSource` | `SOURCE_VALID` | source facts valid | start decode/preparation outside callback | `PreparingSource` | Single file, folder, package, playlist, and m3u validation do not touch callback. |
| `ValidatingSource` | `SOURCE_INVALID` | validation failed | publish validation details and warnings | `InvalidSource` | Play, seek, and item transport are disabled or rejected. |
| `ValidatingSource` | `CLEAR_SOURCE` | any | cancel request and clear display | `NoSource` | Ignore later completions by request ID. |
| `PreparingSource` | `PREPARE_COMPLETE` | `requestId == activeRequestId && playbackPolicyAllows` | install stopped decoded-memory source through quiesced handoff | `ReadyStopped` | Do not auto-play after preparation. |
| `PreparingSource` | `PREPARE_COMPLETE` | `sourceSampleRate != deviceSampleRate && !approvedSrcActive` | install source only if policy allows stopped inspection, publish SRC unavailable | `BlockedSrcUnavailable` | No hidden SRC path may be invented. |
| `PreparingSource` | `PREPARE_COMPLETE` | `!hasOutputDevice` | install source only if safe, publish no-device warning | `BlockedNoOutputDevice` | No output device means no playback. |
| `PreparingSource` | `PREPARE_FAILED` | decode, allocation, or handoff failed outside callback | publish error | `InvalidSource` | Failure is not callback-originated. |
| `PreparingSource` | `CANCEL_PREPARATION` | user cancels long task | mark active request cancelled | `CancellingPreparation` | Worker must not be joined from callback. |
| `PreparingSource` | `NEWER_SOURCE_REQUESTED` | user selects another source | mark current request stale | `CancellingPreparation` | Later completion from old request is ignored. |
| `PreparingSource` | `STALE_PREPARE_COMPLETE` | `requestId != activeRequestId` | discard result | `StalePreparationIgnored` | Do not publish stale source to audio runtime. |
| `StalePreparationIgnored` | `CURRENT_PREPARATION_CONTINUES` | newer request exists | keep current request active | `PreparingSource` | UI may show current source name and progress. |
| `CancellingPreparation` | `CANCEL_CONFIRMED` | cancellation observed | clear pending request | `Cancelled` | Worker resources are owned off audio thread. |
| `Cancelled` | `CLEAR_SOURCE` | any | clear selection context | `NoSource` | Stable empty state. |
| `Cancelled` | `OPEN_*` or `IMPORT_*` | user chooses another source | start selection | `SelectingSource` | Same as opening from `NoSource`. |
| `InvalidSource` | `RETRY` | previous selection can be retried | create new request ID | `ValidatingSource` | Retry does not reuse partial callback state. |
| `InvalidSource` | `OPEN_*` or `IMPORT_*` | user selects another source | launch chooser | `SelectingSource` | Replace invalid context. |
| `InvalidSource` | `CLEAR_SOURCE` | any | clear context | `NoSource` | Remove validation error. |
| `ReadyStopped` | `PLAY` | `hasPreparedSource && playbackPolicyAllows` | set play intent outside callback | `Playing` | Starts from current stopped position, normally 0. |
| `ReadyStopped` | `PLAY` | rate mismatch and no approved SRC | publish SRC unavailable warning | `BlockedSrcUnavailable` | No hidden SRC. |
| `ReadyStopped` | `PLAY` | no output device | publish no-device warning | `BlockedNoOutputDevice` | Output silence. |
| `Playing` | `PAUSE` | current state is playing | clear play intent outside callback | `Paused` | Preserve source read position. |
| `Paused` | `PLAY` | `playbackPolicyAllows` | set play intent outside callback | `Playing` | Resume from preserved position. |
| `Playing` | `STOP` | `callbackQuiescedForSourceMutation` | clear play intent, quiesce, set read position 0, reattach | `ReadyStopped` | Stop resets to beginning. |
| `Paused` | `STOP` | `callbackQuiescedForSourceMutation` | quiesce, set read position 0 | `ReadyStopped` | Does not start playback. |
| `Ended` | `STOP` | `hasPreparedSource` | set read position 0 outside callback | `ReadyStopped` | Ended can be reset without auto-play. |
| `ReadyStopped` | `STOP` | `hasPreparedSource` | set read position 0 if needed | `ReadyStopped` | Idempotent. |
| `Playing` | `SOURCE_ENDED` | callback publishes ended atomic | clear play intent outside callback on UI poll | `Ended` | Callback publishes status only, no UI calls. |
| `Ended` | `PLAY` | `hasPreparedSource && playbackPolicyAllows` | capture return state as `Playing`, quiesce, seek to 0 | `Seeking` | Restart is modelled as quiesced seek before play. |
| `Ended` | `PLAY` | playback blocked | publish appropriate blocked reason | blocked state | Does not restart until guard clears. |
| `ReadyStopped`, `Paused`, `Playing` | `SEEK_DRAG_STARTED` | `hasPreparedSource` | suspend slider auto-follow, record preview target | same stable state | UI-only preview, no source mutation. |
| `ReadyStopped`, `Paused`, `Playing` | `SEEK_DRAG_UPDATED` | preview target within display range | update preview readout only | same stable state | Clamp visually to `[0, sourceLengthSamples]`. |
| `ReadyStopped`, `Paused`, `Playing`, `Ended` | `SEEK_COMMITTED` | `seekTargetWithinSourceLength && callbackQuiescedForSourceMutation` | capture `returnState`, quiesce, set next read position | `Seeking` | If user was paused, return to `Paused`, not `Playing`. |
| `ReadyStopped`, `Paused`, `Playing` | `SEEK_BACK` | `hasPreparedSource` | compute `max(0, position - step)` then seek | `Seeking` | Same quiesced path as absolute seek. |
| `ReadyStopped`, `Paused`, `Playing` | `SEEK_FORWARD` | `hasPreparedSource` | compute `min(length, position + step)` then seek | `Seeking` | If clamped to end, may enter `Ended` on completion. |
| `Seeking` | `SEEK_COMPLETE` | `returnState == Playing && playbackPolicyAllows` | restore play intent | `Playing` | Only resumes if the prior stable state was playing. |
| `Seeking` | `SEEK_COMPLETE` | `returnState == Paused` | keep play intent cleared | `Paused` | Required paused-seek behavior. |
| `Seeking` | `SEEK_COMPLETE` | `returnState == ReadyStopped || returnState == Ended` | keep play intent cleared | `ReadyStopped` | Ended restart uses return state `Playing`; ordinary ended seek does not. |
| `Seeking` | `SEEK_FAILED` | seek failed outside callback | clear play intent, publish error | `InvalidSource` | Do not keep a half-mutated source attached. |
| `NoSource`, `InvalidSource` | `SEEK_*` | no prepared source | reject | same state | Disable seek controls or show no-source status. |
| `Playing`, `Paused`, `ReadyStopped`, `Ended` | `NEXT_ITEM` | `hasNextItem && callbackQuiescedForSourceMutation` | capture `returnState`, push current item into back history, select next item | `SwitchingItem` | Playlist order, not browser history. |
| `Playing`, `Paused`, `ReadyStopped`, `Ended` | `PREVIOUS_ITEM` | `hasPreviousItem && callbackQuiescedForSourceMutation` | capture `returnState`, push current item into forward history if policy uses it, select previous item | `SwitchingItem` | Previous means adjacent playlist/package item. |
| `Playing`, `Paused`, `ReadyStopped`, `Ended` | `NEXT_ITEM` | no next item | reject and keep current state | same state | No wrap unless product explicitly adds wrap mode later. |
| `Playing`, `Paused`, `ReadyStopped`, `Ended` | `PREVIOUS_ITEM` | no previous item | reject and keep current state | same state | No wrap by default. |
| `Playing`, `Paused`, `ReadyStopped`, `Ended` | `GO_BACK` | `navigationHistoryBack` not empty | capture `returnState`, move current item to forward history, select previous history item | `SwitchingItem` | Browser-style history, distinct from playlist previous. |
| `Playing`, `Paused`, `ReadyStopped`, `Ended` | `GO_FORWARD` | `navigationHistoryForward` not empty | capture `returnState`, move current item to back history, select forward history item | `SwitchingItem` | Browser-style history. |
| `SwitchingItem` | `ITEM_SELECTED` | target item requires decode/preparation | start item validation/preparation outside callback | `PreparingSource` | Existing source is already quiesced or detached. |
| `SwitchingItem` | `ITEM_READY` | `returnState == Playing && playbackPolicyAllows` | install stopped decoded source, then restore play intent | `Playing` | Only returns to playing if user was playing before item switch. |
| `SwitchingItem` | `ITEM_READY` | `returnState == Paused` | install stopped decoded source, keep play intent cleared | `Paused` | Do not force resume. |
| `SwitchingItem` | `ITEM_READY` | `returnState == ReadyStopped || returnState == Ended` | install stopped decoded source | `ReadyStopped` | Ended item switch does not auto-play unless explicitly requested. |
| `SwitchingItem` | `ITEM_INVALID` | target item invalid and no automatic valid target chosen | publish invalid-item warning | `BlockedInvalidPlaylistItem` | Invalid playlist entries must be visible. |
| `SwitchingItem` | `ITEM_PREPARE_FAILED` | no playable fallback | publish failure | `InvalidSource` | Source/package/playlist cannot proceed. |
| Any source/transport stable state | `REPLACE_SOURCE_REQUESTED` | user requests replacement | capture source replacement intent | `ReplacingSource` | If playing, first clear play intent and quiesce. |
| `ReplacingSource` | `OLD_SOURCE_DETACHED` | `callbackQuiescedForSourceMutation` | release old source outside callback | `SelectingSource` | Replacement leaves the new source stopped after preparation. |
| `ReplacingSource` | `CLEAR_SOURCE` | any | detach/quiesce and clear source context | `NoSource` | No hidden resume. |
| `ReadyStopped`, `Playing`, `Paused`, `Ended` | `SELECT_ONE_TO_ONE` | user selects production mode | capture `returnState`, set mode outside callback | `ChangingOutputMode` | Default production mode. Plays matching active outputs and reports partial output when not full-width. |
| `ReadyStopped`, `Playing`, `Paused`, `Ended`, blocked states | `SELECT_MONO_DOWNMIX` | user selects local monitor mode | capture `returnState`, set mode outside callback | `ChangingOutputMode` | Mark monitor-only and not bit-perfect. |
| `ChangingOutputMode` | `MODE_APPLIED` | `returnState == Playing && playbackPolicyAllows` | restore play intent | `Playing` | Only resumes because prior state was playing and mode is safe. |
| `ChangingOutputMode` | `MODE_APPLIED` | `returnState == Paused && playbackPolicyAllows` | keep play intent cleared | `Paused` | Output change while paused does not start playback. |
| `ChangingOutputMode` | `MODE_APPLIED` | `returnState == ReadyStopped || returnState == Ended` | keep play intent cleared | `ReadyStopped` | Ended mode change returns to stopped/ready display. |
| `ChangingOutputMode` | `MODE_APPLIED` | no approved SRC path | publish blocked warning | `BlockedSrcUnavailable` | No hidden SRC. |
| `ChangingOutputMode` | `MODE_APPLIED` | no output device | publish no-device warning | `BlockedNoOutputDevice` | Playback disabled. |
| `BlockedSrcUnavailable` | `DEVICE_CHANGED` | `sourceSampleRate == deviceSampleRate || approvedSrcActive` | update device/SRC facts | `ReadyStopped` | Native-rate repair or approved SRC path clears block. |
| `BlockedNoOutputDevice` | `DEVICE_CHANGED` | `hasOutputDevice && playbackPolicyAllows` | update device facts | `ReadyStopped` | Require user Play again after device appears. |
| `Playing` | `DEVICE_CHANGED` | active outputs remain at least one | update device facts, continue available 1:1 outputs | `Playing` | Partial 1:1 playback stays audible on matching active outputs. |
| `Playing` | `DEVICE_CHANGED` | no output device | clear play intent, output silence, publish warning | `BlockedNoOutputDevice` | Device disappearance must pause or stop safely. |
| `Playing` | `DEVICE_CHANGED` | source/device rates mismatch and no approved SRC | clear play intent, publish warning | `BlockedSrcUnavailable` | Rebuild/reprepare any approved SRC outside callback before playback. |
| Stable or blocked state | `SET_VOLUME` | finite `volumeLinear` target | update target outside callback, recompute bit-perfect display | `ChangingVolume` then return | Volume does not reset source, change item, or start playback. |
| Stable or blocked state | `RESET_VOLUME_UNITY` | any | set volume target to 1.0 outside callback | `ChangingVolume` then return | Bit-perfect may become true only if all other conditions are true. |
| Any state | `TOGGLE_METADATA_TRAY` | any | update UI expansion state | same state | Metadata is display-only and cannot mutate routing or transport. |
| Any state | `VIEW_SOURCE_VALIDATION_DETAILS` | any | show existing validation snapshot | same state | Formatting outside callback. |
| Any state | `VIEW_WARNINGS` | any | show warning panel | same state | Warning aggregation outside callback. |
| Any state | `VIEW_REPORT_PROOF_LABELS` | any | show proof lane labels | same state | Labels must remain conservative. |
| Any state | `VIEW_CHANNEL_MAPPING_SUMMARY` | any | show routing summary | same state | Does not mutate routing. |
| Any state | `VIEW_METERS` | any | draw meter snapshots | same state | UI reads callback-published fixed atomics at display cadence. |
| Any state | `CLEAR_SOURCE` | if source installed, `callbackQuiescedForSourceMutation` | clear play intent, detach source, clear context | `NoSource` | Source destruction outside callback. |

## 3. Control-To-Event Map

| UI control | Event or events | State effect | Notes |
|---|---|---|---|
| Open File | `OPEN_FILE_REQUESTED`, `SOURCE_SELECTED` | `NoSource` or stable source state to `SelectingSource`, then validation/preparation | Single WAV-family file. |
| Open Folder | `OPEN_FOLDER_REQUESTED`, `SOURCE_SELECTED` | same as Open File | Deterministic multi-mono folder. Must validate exact one unambiguous `CH###` token in each filename stem, contiguous from `CH001`. |
| Open Package | `OPEN_PACKAGE_REQUESTED`, `SOURCE_SELECTED` | same source lifecycle | Future package inspection outside callback. |
| Import Playlist | `IMPORT_PLAYLIST_REQUESTED`, `SOURCE_SELECTED` | same source lifecycle | Ordered item descriptors, not callback parsing. |
| Import m3u | `IMPORT_M3U_REQUESTED`, `SOURCE_SELECTED` | same source lifecycle | m3u/m3u8 paths resolved outside callback. Invalid entries become visible item warnings. |
| Replace Current Source | `REPLACE_SOURCE_REQUESTED`, then `OPEN_*` or `IMPORT_*` | current source to `ReplacingSource`, then selection | If playing, quiesce and stop first. Replacement does not auto-play. |
| Clear Source | `CLEAR_SOURCE` | any source state to `NoSource` | Detach/destroy source outside callback. |
| Retry Invalid Source | `RETRY` | `InvalidSource` to `ValidatingSource` | New request ID. |
| Cancel Preparation | `CANCEL_PREPARATION` | `PreparingSource` to `CancellingPreparation` then `Cancelled` | Stale completions ignored. |
| Play | `PLAY` | `ReadyStopped`, `Paused`, or `Ended` to `Playing` through guards | `Ended` first seeks to 0 outside callback. Reject if no prepared source or blocked policy. |
| Pause | `PAUSE` | `Playing` to `Paused` | Clears play intent and preserves position. |
| Stop | `STOP` | `Playing`, `Paused`, `Ended`, or `ReadyStopped` to `ReadyStopped` | Clears play intent and resets position to 0 outside callback. |
| Seek slider drag start | `SEEK_DRAG_STARTED` | UI overlay only | Suspends auto-follow. |
| Seek slider update | `SEEK_DRAG_UPDATED` | UI overlay only | Updates preview target and clamps. |
| Seek slider release | `SEEK_COMMITTED` | stable state to `Seeking`, then back to captured state | If user was paused, return paused. |
| Seek to absolute position | `SEEK_COMMITTED` | same as slider release | Quiesced source-position mutation. |
| Seek back | `SEEK_BACK` | stable state to `Seeking`, then back | Computes relative target and clamps to 0. |
| Seek forward | `SEEK_FORWARD` | stable state to `Seeking`, then back | Computes relative target and clamps to source length. |
| Previous item | `PREVIOUS_ITEM` | stable state to `SwitchingItem` | Adjacent playlist/package item. No wrap by default. |
| Next item | `NEXT_ITEM` | stable state to `SwitchingItem` | Adjacent playlist/package item. No wrap by default. |
| Go back | `GO_BACK` | stable state to `SwitchingItem` | Browser-style navigation history, not previous playlist item. |
| Go forward | `GO_FORWARD` | stable state to `SwitchingItem` | Browser-style navigation history, not next playlist item. |
| Select `1:1 discrete` | `SELECT_ONE_TO_ONE` | stable or blocked state to `ChangingOutputMode` | Production-preserving, only bit-perfect candidate. Can block on output capacity. |
| Select `Mono downmix` | `SELECT_MONO_DOWNMIX` | stable or blocked state to `ChangingOutputMode` | Local monitor, output 1 only, not bit-perfect. |
| Volume slider | `SET_VOLUME` | transient `ChangingVolume`, then return | Does not reset or start transport. |
| Reset volume to unity | `RESET_VOLUME_UNITY` | transient `ChangingVolume`, then return | Bit-perfect only if other guards also true. |
| Output device selector or reconfigure device | `DEVICE_CHANGED` | may stay stable, enter blocked, or clear blocked | Device facts collected outside callback. Device disappearance outputs silence. |
| Toggle metadata tray | `TOGGLE_METADATA_TRAY` | same state | Metadata display only. |
| View source validation details | `VIEW_SOURCE_VALIDATION_DETAILS` | same state | Uses stored validation snapshot. |
| View warnings | `VIEW_WARNINGS` | same state | UI-only display. |
| View report/proof labels | `VIEW_REPORT_PROOF_LABELS` | same state | Do not upgrade proof claims without human/hardware evidence. |
| View channel mapping summary | `VIEW_CHANNEL_MAPPING_SUMMARY` | same state | Read-only routing summary. |
| View meters | `VIEW_METERS` | same state | Always-visible CH001-CH030 plus LFE source meters and Mono Monitor Out meter. |

Keyboard bindings can map onto the same events: Space to `PLAY` or `PAUSE` depending on current state, Escape to `STOP`, Left to `SEEK_BACK`, Right to `SEEK_FORWARD`.

## 4. State Taxonomy

### Stable States

- `NoSource`: no selected or prepared source. Transport events except open/import are rejected.
- `ReadyStopped`: valid prepared decoded source installed, play intent cleared, position at start or a stopped position. Stop normalizes position to 0.
- `Playing`: play intent set, callback may pull from the prepared decoded-memory source and publish bounded progress/meter/status atomics.
- `Paused`: play intent cleared, current source position preserved.
- `Ended`: source reached end, play intent cleared, progress indicates source length. Play restarts through quiesced seek-to-zero.
- `InvalidSource`: selected source, item, package, playlist, or m3u failed validation/preparation.
- `Cancelled`: user cancelled a pending preparation. No prepared replacement has been installed.

### Transient States

- `SelectingSource`: chooser or selection UI is active.
- `ValidatingSource`: file, folder, package, playlist, or m3u is being validated outside callback.
- `PreparingSource`: selected source or item is being decoded/prepared outside callback.
- `CancellingPreparation`: active background request is being cancelled or made stale.
- `StalePreparationIgnored`: stale completion was received and discarded because its request ID is not current.
- `ReplacingSource`: current source is being detached and cleared outside callback before a new selection.
- `Seeking`: source read position mutation is in flight. It requires callback quiescence.
- `SwitchingItem`: playlist/package/history item change is in flight. It requires stopping/quiescing before source lifetime mutation.
- `ChangingOutputMode`: output mode switch is being applied outside callback.
- `ChangingVolume`: volume target change is being applied outside callback.

### Blocked States

Blocked states have a prepared source or a meaningful source context but playback cannot proceed until a guard changes. They are not generic errors.

- `BlockedInsufficientOutputs`: selected mode has no active output channel available. Partial `1:1 discrete` with one or more active outputs is not blocked.
- `BlockedSrcUnavailable`: source and device rates differ and no approved active SRC path exists.
- `BlockedNoOutputDevice`: no usable Core Audio output device is visible or configured.
- `BlockedInvalidPlaylistItem`: current playlist/package/m3u target is invalid, even if the container has other valid items.
- `BlockedDeviceReconfiguration`: optional implementation state while device facts are being refreshed. It should resolve to a stable or blocked state quickly.

### Error States

- `InvalidSource`: validation failure, unsupported file, multi-mono token failure, duplicate/missing channel, mismatched rate/depth/length, unsupported package, or playlist with no valid playable items.
- `PrepareFailed`: can be represented as `InvalidSource` with `errorKind = PrepareFailed`.
- `SeekFailed`: can be represented as `InvalidSource` or a recoverable warning if the installed source remains valid.
- `OutputModeApplyFailed`: can resolve to prior stable state if no runtime source mutation occurred, otherwise blocked/error with play intent cleared.

### Orthogonal Or Derived Display States

These are computed from graph context and can be displayed without changing transport state:

- `BitPerfect`: true only for prepared, `1:1 discrete`, native-rate, no SRC, unity volume, unmodified playback.
- `NotBitPerfectMono`: `Mono downmix` selected.
- `NotBitPerfectVolume`: `volumeLinear != 1.0` after tolerance.
- `SRCRequired`: source and device rates differ.
- `SRCActiveNotBitPerfect`: approved SRC path is active.
- `SRCUnavailableBlocked`: no approved SRC path is active when policy requires one.
- `PartialOneToOneOutput`: active outputs below routed 1:1 width, but at least one matching output is playable.
- `IgnoredChannelsAbove32`: `sourceChannels > 32` in `1:1 discrete`.
- `MonitorOnly`: mono path selected or displayed.
- `SourceInvalid`: validation result failed.
- `MetadataDisplayOnly`: sidecar data is shown but cannot mutate routing.
- `ProofUnavailable`: no Dante/physical proof evidence.
- `CoreAudioVisibleOnly`: device visible to Wave Relay, not proof of Dante route or speaker output.
- `BlackHoleVisibleOnly`: virtual device visible, not physical proof.
- `DVSVisibleOnly`: DVS visible, not Dante Controller route proof and not speaker proof.
- `AppMeteredOnly`: app meters moved, not physical speaker proof.
- `DanteRouteEvidencePresent`: only if separate route export/human evidence exists.
- `PhysicalSpeakerProofPresent`: only if capture or human speaker evidence exists.

## 5. Graph Context Data Model

This is a documentation schema, not application source code.

```text
PlaybackGraphContext
  sourceKind:
    NoSource | SingleWavFamilyFile | MultiMonoFolder | FilePackage | Playlist | M3uPlaylist
  sourcePathOrPackageId: optional string
  sourceDisplayName: optional string
  activeRequestId: integer
  completedRequestId: optional integer

  sourceValid: boolean
  sourceValidationStatus:
    Unknown | Valid | Invalid | PartialValid | Cancelled | StaleIgnored
  validationErrors: list<ValidationIssue>
  validationWarnings: list<Warning>

  sourcePrepared: boolean
  preparedSourceShape:
    None | DecodedMemorySource
  preparedSourceInstalledStopped: boolean

  sourceChannels: integer
  routedChannels: integer              # min(sourceChannels, 32) for 1:1 program path
  ignoredChannels: integer             # max(sourceChannels - 32, 0) for 1:1
  monoIncludedChannels: integer         # all finite readable source channels when safe
  sampleRate: integer
  bitsPerSample: integer
  durationSeconds: double
  sourceLengthSamples: int64
  positionSamples: int64

  playlistItems: list<PlaylistItem>
  currentItemIndex: integer or null
  playlistInvalidEntryCount: integer
  navigationHistoryBack: stack<NavigationTarget>
  navigationHistoryForward: stack<NavigationTarget>

  transportState:
    NoSource | ReadyStopped | Playing | Paused | Ended | Seeking | SwitchingItem | Blocked | InvalidSource
  lastStableTransportState:
    ReadyStopped | Playing | Paused | Ended | BlockedInsufficientOutputs | BlockedSrcUnavailable | BlockedNoOutputDevice
  returnStateAfterTransient:
    ReadyStopped | Playing | Paused | Ended | BlockedInsufficientOutputs | BlockedSrcUnavailable | BlockedNoOutputDevice
  playIntent: boolean
  seekTargetSamples: int64 or null
  seekStepSamples: int64
  autoFollowSuspendedByDrag: boolean

  outputMode:
    OneToOneDiscrete | MonoDownmix
  activeOutputChannels: integer
  audibleOneToOneChannels: integer     # min(routedChannels, activeOutputChannels) for playable 1:1
  fullWidthOneToOneAvailable: boolean  # activeOutputChannels >= routedChannels in 1:1
  hasOutputDevice: boolean
  outputDeviceId: optional string
  outputDeviceName: optional string
  deviceSampleRate: integer or null
  deviceVisibleKind:
    Unknown | BuiltIn | Aggregate | BlackHole | DanteVirtualSoundcard | OtherCoreAudio

  srcApproved: boolean
  srcActive: boolean
  srcPathLabel: optional string
  srcRequired: boolean                  # sampleRate != deviceSampleRate
  sampleRatePolicyAllows: boolean       # sampleRate == deviceSampleRate || srcActive && srcApproved

  volumeLinear: double                  # 1.0 means unity
  volumeDb: double
  volumeIsUnity: boolean

  warnings: set<WarningCode>
  blockedReason:
    None | InsufficientOutputs | SrcUnavailable | NoOutputDevice | InvalidPlaylistItem | DeviceReconfiguration
  bitPerfectStatus:
    Unknown | BitPerfect | NotBitPerfect
  bitPerfectReasons: set<BitPerfectReason>

  proofLane:
    AppOnly | CoreAudioVisible | VirtualDeviceVisible | DanteVisible | DanteRouteEvidence | PhysicalSpeakerProof
  proofLabels: set<ProofLabel>
  reportLabels: set<ReportLabel>
```

`PlaylistItem` should include at least: `itemId`, `sourceKind`, `pathOrUri`, `displayName`, `validationStatus`, `duration`, `sampleRate`, `channels`, `warnings`, and `lastPreparedRequestId`.

`WarningCode` should include at least: `IgnoredChannelsAbove32`, `InsufficientOutputs`, `NoOutputDevice`, `SrcRequired`, `SrcUnavailable`, `SrcActiveNotBitPerfect`, `MonoMonitorOnly`, `VolumeNotUnity`, `MetadataDisplayOnly`, `PlaylistPartialInvalid`, `DvsNotDanteProof`, `BlackHoleNotPhysicalProof`, `AppMetersNotSpeakerProof`, and `PhysicalProofUnavailable`.

## 6. Use-Case Walkthroughs

### 6.1 Open valid single file and play

1. User clicks Open File.
2. Graph enters `SelectingSource`.
3. User chooses a WAV-family file.
4. Graph enters `ValidatingSource`.
5. Validation succeeds outside callback.
6. Graph enters `PreparingSource` and decodes/prepares the source outside callback.
7. Preparation completes with a decoded-memory source and compatible output policy.
8. Graph enters `ReadyStopped` with position 0 and play intent cleared.
9. User clicks Play.
10. Guard `playbackPolicyAllows` passes.
11. Graph enters `Playing` and sets play intent outside callback.

### 6.2 Open invalid file

1. User clicks Open File and chooses an unsupported, unreadable, or invalid file.
2. Graph enters `ValidatingSource`.
3. Validation fails outside callback.
4. Graph enters `InvalidSource` with validation details.
5. Play, seek, next, and previous are rejected because `hasPreparedSource` is false.
6. User can Retry, Clear Source, or choose another source.

### 6.3 Open 32-channel multi-mono folder on stereo output

1. User clicks Open Folder.
2. Folder validation runs outside callback.
3. Each mono file must contain exactly one unambiguous `CH###` token in its stem, and channels must be contiguous from `CH001`.
4. Validation and preparation succeed for 32 decoded source channels.
5. Current output mode is default `1:1 discrete`.
6. Active output channels are 2, routed channels are capped at 31.
7. Graph enters `ReadyStopped`; Play is allowed.
8. Playback maps CH001 to output 1 and CH002 to output 2. CH003-CH031 are inaudible on this device; CH032 is decoded but outside the 31-channel 1:1 surface.
9. UI shows `1:1 partial output - not bit-perfect` and explains that full-width proof needs more active outputs.

### 6.4 Switch from partial 1:1 to mono downmix

1. Graph is in `ReadyStopped`, `Paused`, or `Playing` with partial 1:1 because a multichannel source is selected on a stereo device.
2. User explicitly selects `Mono downmix`.
3. Graph enters `ChangingOutputMode`.
4. Mode is applied outside callback.
5. Guard `activeOutputChannels >= 1` passes.
6. Graph returns to the prior stable transport state where allowed, with warnings: monitor-only, not bit-perfect, output 1 only, no physical speaker proof.
7. User clicks Play if currently stopped.
8. Graph enters or remains `Playing` in mono monitor mode.

### 6.5 Pause, seek, then resume paused

1. User is in `Playing`.
2. User clicks Pause.
3. Graph enters `Paused`, play intent cleared, source position preserved.
4. User drags the seek slider.
5. Drag start/update only affect UI preview and suspend auto-follow.
6. On release, graph enters `Seeking`.
7. Runtime quiesces the callback before setting the decoded source read position.
8. Seek completes.
9. Graph returns to `Paused`, not `Playing`, because `returnState == Paused`.

### 6.6 Play, seek, continue playing

1. User is in `Playing`.
2. User commits a seek target.
3. Graph captures `returnState = Playing` and enters `Seeking`.
4. Runtime clears or gates play intent as needed, quiesces, sets read position, and reattaches.
5. Seek completes and output policy still allows playback.
6. Graph returns to `Playing` and restores play intent.

### 6.7 Stop and reset

1. User is in `Playing`, `Paused`, or `Ended`.
2. User clicks Stop.
3. Graph clears play intent.
4. Runtime quiesces before setting source read position to 0.
5. Graph enters `ReadyStopped` with position 0.
6. Stop from `ReadyStopped` is idempotent.

### 6.8 Ended then Play

1. Callback publishes ended status through fixed atomics.
2. UI/background state observes it and graph enters `Ended` with play intent cleared.
3. User clicks Play.
4. Graph captures `returnState = Playing` for restart, enters `Seeking`, and seeks to sample 0 outside callback.
5. Seek completes and playback policy passes.
6. Graph enters `Playing`.

### 6.9 Replace source while playing

1. User is in `Playing`.
2. User requests source replacement.
3. Graph enters `ReplacingSource`.
4. Play intent is cleared.
5. Callback is quiesced.
6. Old source is detached and destroyed outside callback.
7. Graph enters `SelectingSource`, then `ValidatingSource`, then `PreparingSource` for the new selection.
8. New source installs stopped.
9. Graph enters `ReadyStopped`, not `Playing`.

### 6.10 Playlist next/previous

1. User has a playlist or package with multiple valid items.
2. User clicks Next.
3. Guard `hasNextItem` passes.
4. Graph enters `SwitchingItem`, captures the prior stable transport state, and pushes the current item into navigation history.
5. Current source is stopped/quiesced if needed.
6. Target item validates/prepares outside callback.
7. If user was playing before Next, graph returns to `Playing` when the target is ready and policy allows.
8. If user was paused before Next, graph returns to `Paused`.
9. Previous works on adjacent playlist order. Go Back/Go Forward use navigation history instead.

### 6.11 M3U import with invalid entry

1. User imports an m3u playlist.
2. Parsing and path resolution happen outside callback.
3. One entry is invalid or missing.
4. If at least one playable item exists, graph records `PlaylistPartialInvalid`, chooses the first valid item as active, and continues to `PreparingSource`.
5. UI shows the invalid entry in validation details and warnings.
6. If user explicitly navigates to the invalid item, graph enters `BlockedInvalidPlaylistItem` or skips only if a future explicit skip-invalid policy is chosen and displayed.
7. If no playable entries exist, graph enters `InvalidSource`.

### 6.12 Device output count changes while playing

1. User is playing in `1:1 discrete`.
2. Device changes or reconfigures and active outputs drop below routed channels but remain at least one.
3. UI/device status model receives `DEVICE_CHANGED` outside callback.
4. Graph remains `Playing`.
5. Callback continues rendering source channel N to active output channel N for available outputs.
6. UI reports partial 1:1 and not bit-perfect/full-width proof.
7. If the device disappears entirely or active outputs fall to zero, graph enters `BlockedNoOutputDevice` or `BlockedInsufficientOutputs` and clears play intent.

### 6.13 Volume change and bit-perfect status

1. User is in `Playing` in `1:1 discrete`, native-rate, unity volume.
2. Bit-perfect display is true.
3. User moves volume slider to non-unity.
4. Graph enters `ChangingVolume` or treats it as an internal action.
5. Volume target is updated outside callback; callback only reads the target and advances smoothing.
6. Graph returns to `Playing`.
7. Bit-perfect display becomes false because volume is non-unity.
8. User resets volume to unity.
9. Bit-perfect can become true only if source rate equals device rate, no SRC is active, output mode is `1:1 discrete`, and no other audible modification is active.

## 7. Rejected Or Unsafe Transitions

- `PLAY` from `NoSource`: reject. There is no prepared source.
- `PLAY` from `InvalidSource`: reject. Validation/preparation failed.
- `PLAY` from `ReadyStopped` when `1:1 discrete` active and `activeOutputChannels < routedChannels`: play matching active outputs and report partial 1:1; do not switch to mono automatically.
- `PLAY` when no output device is visible: enter `BlockedNoOutputDevice`.
- `PLAY` when source/device rates mismatch and no approved active SRC path exists: enter `BlockedSrcUnavailable`.
- `SEEK_*` from `NoSource` or `InvalidSource`: reject.
- `SEEK_COMMITTED` without `callbackQuiescedForSourceMutation`: reject.
- `STOP` that resets source read position while callback is active: reject.
- `SOURCE_REPLACE` while callback can still pull from the old source: reject.
- `NEXT_ITEM` at the last item: reject unless future wrap mode is explicit and visible.
- `PREVIOUS_ITEM` at the first item: reject unless future wrap mode is explicit and visible.
- `GO_BACK` with empty back history: reject.
- `GO_FORWARD` with empty forward history: reject.
- `ITEM_READY` that returns to `Playing` when the prior stable state was `Paused` or `ReadyStopped`: reject.
- `SEEK_COMPLETE` that returns to `Playing` when the prior stable state was `Paused`: reject.
- `MODE_APPLIED` that starts playback after an output-mode change from `Paused`: reject.
- Any automatic switch from `1:1 discrete` to `Mono downmix`: reject.
- Bit-perfect true while `Mono downmix` is selected: reject.
- Bit-perfect true while `volumeLinear` is non-unity: reject.
- Bit-perfect true while SRC is active or required: reject.
- Bit-perfect true while production channels are remapped, normalized, downmixed, bass-managed, soloed, muted, partially unaudible, or otherwise modified: reject.
- Treating source channels above CH031 as routed 1:1 outputs: reject. They can contribute to mono monitoring when readable and safe.
- Stereo downmix, normalization, or bass management in mono monitor mode: reject.
- Parsing playlist, m3u, JSON, XML, YAML, metadata, sidecars, images, or filenames in the audio callback: reject.
- File I/O, folder scans, reader construction, source destruction, source reset, source seek, SRC setup, device enumeration, warning formatting, UI calls, logging, allocation, locks, waits, thread joins, networking, or report generation in the audio callback: reject.
- Treating `AudioTransportSource`, `AudioFormatReaderSource`, `BufferingAudioSource`, or `TimeSliceThread` as callback-approved merely because they are JUCE classes: reject without a separate callback reachability audit and ADR.
- Claiming app meter movement proves physical speaker output: reject.
- Claiming Core Audio visibility, BlackHole visibility, or DVS visibility proves Dante routing or Sonic Sphere physical output: reject.
- Letting sidecar metadata silently mutate channel count, routing, output mode, transport state, or device configuration: reject.

## 8. Implementation Guidance For A Future Code Agent

Use this graph as the UI/background intent model. Do not move graph work into the realtime callback.

Recommended implementation shape:

1. Keep a single UI/background reducer or statechart that owns `PlaybackGraphContext`.
2. Treat the callback as a bounded renderer with atomics for play intent, master-gain target, progress, status, and meters.
3. Keep source open, validation, playlist/m3u parsing, metadata, sidecar parsing, album-art path checks, decoding, and source handoff in UI/background lanes.
4. Use request IDs for source preparation. A newer source selection must make older completions stale.
5. Install only stopped decoded-memory sources. Do not connect file-backed reader, transport, or buffering chains to callback pulls without a new accepted ADR.
6. For Stop, Seek, item switch, replacement, reset, and source destruction, quiesce the callback before mutating source position or lifetime.
7. Preserve `returnStateAfterTransient` for Seek, item switching, output-mode switching, and volume changes. This prevents a paused user from being forced back into playback.
8. Keep `1:1 discrete` as the default. If active outputs are fewer than routed source channels, play matching channels and explain that the output is partial and not full-width proof. Never silently switch to mono to make more channels audible.
9. Keep `Mono downmix` explicit, local, output 1 only, and visibly not bit-perfect. Do not add stereo downmix, normalization, bass management, or speaker proof claims.
10. Treat sample-rate mismatch as a visible policy decision. If an approved SRC path exists and is active, playback can proceed but is not bit-perfect. If no approved path exists, enter `BlockedSrcUnavailable`; do not invent hidden conversion.
11. Device changes while playing should fail safe: continue partial 1:1 when at least one output remains, but clear play intent and output silence if the device disappears or no active output remains. Require explicit resume after a true blocked-device repair unless a later product decision says otherwise.
12. Keep metadata sidecars display-only. They may improve labels and warnings but must not silently alter routing or transport.
13. Proof labels must be conservative. App-local facts and virtual-device visibility are useful diagnostics, not Dante route proof and not physical speaker proof.
14. Add tests around all guards, especially paused seek, output-mode change while paused, replacement while playing, insufficient outputs, SRC unavailable, stale preparation, playlist invalid entries, and bit-perfect truth conditions.

## 9. Minimum Test Matrix Suggested By The Graph

- Open valid single WAV-family file to `ReadyStopped`.
- Open invalid file to `InvalidSource`.
- Open valid multi-mono folder with flexible `CH###` tokens to `ReadyStopped`, including partial 1:1 on stereo output.
- Reject duplicate, missing, ambiguous, non-mono, mismatched-length, mismatched-rate, and mismatched-depth multi-mono folders.
- Prepare source A, then choose source B before A completes. A completion is ignored.
- Play from ready, pause, resume, stop reset.
- Seek while playing returns to playing.
- Seek while paused returns to paused.
- Stop and seek both quiesce before read-position mutation.
- Replace source while playing clears play intent and installs replacement stopped.
- `1:1 discrete` plays matching active outputs and reports partial output when not full-width.
- `Mono downmix` plays on at least one output and marks not bit-perfect.
- Non-unity volume marks not bit-perfect without changing transport state.
- SRC active marks not bit-perfect; SRC unavailable blocks if no approved path exists.
- Device disappearance while playing enters blocked/no-device and outputs silence.
- Playlist Next/Previous preserve or clear play intent according to prior stable state.
- Go Back/Go Forward use history, not playlist adjacency.
- M3U invalid entry is visible and never parsed in callback.
- Proof labels never escalate from app meters or virtual-device visibility to physical speaker proof.
