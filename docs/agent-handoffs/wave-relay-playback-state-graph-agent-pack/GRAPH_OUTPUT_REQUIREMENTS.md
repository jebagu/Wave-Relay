# Graph Output Requirements

The other agent should produce documentation that can guide a future implementation without ambiguity.

## Required Deliverables

### 1. Mermaid State Diagram

Include a Mermaid `stateDiagram-v2` or equivalent. The diagram can use subgraphs if helpful:

- Source lifecycle.
- Transport lifecycle.
- Playlist/item navigation.
- Output mode and warning overlay.

If Mermaid becomes too dense, provide a high-level diagram plus detailed transition tables.

### 2. Transition Table

Columns:

- From state.
- Event/control.
- Guard.
- Action.
- To state.
- Notes/safety constraints.

Every control listed in `TRANSPORT_UI_USE_CASES.md` should appear at least once.

### 3. Control-To-Event Map

Map UI controls to graph events:

- Open File.
- Open Folder.
- Open Package.
- Import Playlist.
- Import m3u.
- Play.
- Pause.
- Stop.
- Seek slider drag start/update/end.
- Seek back.
- Seek forward.
- Previous.
- Next.
- Go back.
- Go forward.
- Output mode selector.
- Volume slider.
- Reset volume.
- Clear source.
- Retry.
- Cancel preparation.

### 4. State Taxonomy

Group states into:

- Stable states.
- Transient states.
- Blocked states.
- Error states.
- Orthogonal or derived display states.

Derived display states may include:

- bit-perfect
- not-bit-perfect
- SRC required
- SRC unavailable
- insufficient outputs
- monitor-only
- source invalid
- proof unavailable

### 5. Graph Context Data Model

Define fields needed to evaluate guards:

- `sourceKind`
- `sourcePathOrPackageId`
- `sourceValid`
- `sourcePrepared`
- `sourceChannels`
- `routedChannels`
- `ignoredChannels`
- `sampleRate`
- `bitsPerSample`
- `duration`
- `playlistItems`
- `currentItemIndex`
- `navigationHistoryBack`
- `navigationHistoryForward`
- `positionSamples`
- `sourceLengthSamples`
- `outputMode`
- `activeOutputChannels`
- `deviceSampleRate`
- `srcApproved`
- `srcActive`
- `volumeLinear`
- `warnings`
- `proofLane`
- `lastStableTransportState`

### 6. Use-Case Walkthroughs

Provide short step-by-step walkthroughs for:

- Open valid single file and play.
- Open invalid file.
- Open 32-channel multi-mono folder on stereo output.
- Switch from blocked 1:1 to mono downmix.
- Pause, seek, then resume paused.
- Play, seek, continue playing.
- Stop and reset.
- Ended then Play.
- Replace source while playing.
- Playlist next/previous.
- m3u import with invalid entry.
- Device output count changes while playing.
- Volume change and bit-perfect status.

### 7. Rejected Transitions

Explicitly list transitions that should be rejected or guarded, such as:

- Play with no prepared source.
- Seek with no prepared source.
- Previous at first item.
- Next at last item.
- 1:1 playback with insufficient active outputs.
- Bit-perfect true while mono downmix is selected.
- Bit-perfect true while volume is non-unity.
- Source replacement without quiescing source lifetime.
- Playlist parsing in callback.

### 8. Implementation Guidance

Give a future implementation agent practical guidance:

- Use graph as UI/background intent, not as realtime callback state.
- Keep runtime playback on the audited decoded-memory handoff until a separate ADR approves another path.
- Preserve prior stable state for transient operations where appropriate.
- Keep `1:1 discrete` default.
- Never silently switch output mode to make audio audible.
- Report proof labels conservatively.

## Naming Guidance

Prefer readable names over terse names.

Good state names:

- `NoSource`
- `SelectingSource`
- `ValidatingSource`
- `PreparingSource`
- `ReadyStopped`
- `Playing`
- `Paused`
- `Seeking`
- `SwitchingItem`
- `ChangingOutputMode`
- `ChangingVolume`
- `Ended`
- `BlockedInsufficientOutputs`
- `BlockedSrcUnavailable`
- `InvalidSource`
- `Cancelled`
- `StalePreparationIgnored`

Good event names:

- `OPEN_FILE_REQUESTED`
- `OPEN_FOLDER_REQUESTED`
- `IMPORT_M3U_REQUESTED`
- `SOURCE_VALID`
- `SOURCE_INVALID`
- `PREPARE_COMPLETE`
- `PREPARE_FAILED`
- `PLAY`
- `PAUSE`
- `STOP`
- `SEEK_REQUESTED`
- `SEEK_COMMITTED`
- `SEEK_FAILED`
- `NEXT_ITEM`
- `PREVIOUS_ITEM`
- `GO_BACK`
- `GO_FORWARD`
- `SELECT_ONE_TO_ONE`
- `SELECT_MONO_DOWNMIX`
- `SET_VOLUME`
- `RESET_VOLUME_UNITY`
- `DEVICE_CHANGED`
- `SOURCE_ENDED`

## Quality Bar

The result should be good enough that a separate implementation agent could build the UI state model and tests without asking basic product questions. It should be explicit about edge cases and conservative about audio safety.
