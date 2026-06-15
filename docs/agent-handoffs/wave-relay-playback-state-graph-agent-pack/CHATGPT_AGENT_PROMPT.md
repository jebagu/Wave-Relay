# Prompt For The Other Agent

You are designing a Playback State Machine Graph for Wave Relay, a macOS JUCE professional audio utility. Your job is documentation and design only. Do not write application source code unless explicitly asked later.

## Your Objective

Create a complete, clear, implementation-ready Playback State Machine Graph that covers Wave Relay's source/package flow, playlist flow, transport controls, seek behavior, output modes, volume changes, warnings, blocked states, and error recovery.

Your graph should help a future implementation agent make good decisions without inventing unsafe audio architecture.

## Product Context

Wave Relay is for WAV-family playback, deterministic multi-mono folders, Core Audio output, always-visible 32-channel meters, a mono monitor path, bit-perfect status, and production-oriented routing/proof workflows.

Wave Relay currently has or intends to have:

- Open a single WAV-family file.
- Open a deterministic multi-mono folder with `CH###` channel tokens.
- Future file packages.
- Future playlists and m3u playlists.
- Play, Pause, Stop.
- Seek with a progress slider.
- Seek back/forward by small steps.
- Skip next/previous track or item.
- Go back and go forward controls.
- Source replacement while stopped or playing.
- `1:1 discrete` output mode.
- `Mono downmix` local monitor mode.
- Master volume changes.
- Always-visible 32-channel program meter and mono meter.
- Source/device/sample-rate/bit-perfect/SRC warnings.
- Device/output capacity warnings.
- Metadata and sidecar display.

## Non-Negotiable Audio Safety Constraints

Keep these constraints visible in the graph notes:

- Do not add or imply a custom audio transport.
- Do not add or imply a custom decoder, resampler, ring buffer, lock-free queue, CoreAudio backend, or metadata parser dependency.
- Do not connect arbitrary file I/O directly to the audio callback.
- Do not create, destroy, reset, seek, or replace audio sources inside the audio callback.
- Do not parse playlists, m3u files, JSON, XML, YAML, images, or metadata inside the audio callback.
- Do not call UI code from the audio callback.
- Runtime seek/reset/source replacement must be outside the callback and quiesced when it mutates source position or lifetime.
- `1:1 discrete` remains the default production-preserving mode.
- `Mono downmix` is monitor-only, not bit-perfect, output 1 only, no stereo, no normalization, no bass management.
- Bit-perfect is only true for prepared, 1:1, native-rate, unity-volume, unmodified playback with no SRC.
- DVS/BlackHole/Core Audio visibility and app meters are not physical Sonic Sphere speaker proof.

## What To Produce

Produce the following markdown deliverables:

1. A Mermaid state diagram for the main graph.
2. A transition table with event, from-state, guard, action, to-state, and notes.
3. A control-to-event map for every UI control.
4. A state taxonomy with stable states, transient states, blocked states, and error states.
5. A data model for graph context, including source kind, source validation, active item index, source position, output mode, volume, device capacity, warnings, and proof labels.
6. A use-case walkthrough for each major scenario.
7. A list of rejected or unsafe transitions.
8. A short implementation guidance section that explains how a future code agent should map this graph onto Wave Relay without adding unsafe runtime behavior.

## Graph Scope

Include these areas:

- Empty/no source.
- Loading/selecting source.
- Validating source.
- Preparing decoded source.
- Ready/stopped.
- Playing.
- Paused.
- Stopped.
- Ended.
- Seeking.
- Seek back/seek forward.
- Skipping next/previous item.
- Going back/forward through playlist history where appropriate.
- Source replacement.
- Playlist/m3u import.
- Output mode switch between `1:1 discrete` and `Mono downmix`.
- Master volume change.
- Blocked due to insufficient active output channels.
- Blocked due to sample-rate/SRC policy if source/device rates mismatch without an approved SRC path.
- Error/invalid source.
- Stale/cancelled background preparation.

## Design Preferences

Prefer a graph that is explicit and readable over clever. Separate source lifecycle from transport lifecycle if that makes the graph easier to reason about, but show how the subgraphs interact.

Use consistent state names. Good examples:

- `NoSource`
- `SelectingSource`
- `ValidatingSource`
- `PreparingSource`
- `ReadyStopped`
- `Playing`
- `Paused`
- `Seeking`
- `SwitchingItem`
- `Ended`
- `Blocked`
- `InvalidSource`
- `Cancelled`

Make guards explicit. Examples:

- `hasPreparedSource`
- `hasNextItem`
- `hasPreviousItem`
- `activeOutputs >= routedChannels`
- `sourceRate == deviceRate || approvedSrcActive`
- `seekTarget within sourceLength`
- `callbackQuiescedForSourceMutation`

## Primary References

The zip includes a `references/` folder. Read at least:

- `original-wave-relay-prd-juce-src-roadmap.md`
- `wave-relay-user-playback-feature-batch.md`
- `adr-0016-quiesced-memory-source-transport-controls.md`
- `adr-0017-explicit-output-mode-ui.md`
- `adr-0018-playback-progress-and-flexible-channel-token-import.md`
- `source-ui-readme.md`
- `source-rt-readme.md`

Use `REFERENCE_MANIFEST.md` for the full list.

## Final Check Before Answering

Before you finalize, verify that your graph:

- Covers all user controls listed above.
- Does not force playback to resume if the user was paused before a seek or output change.
- Keeps source validation/preparation separate from audio callback rendering.
- Handles source replacement while playing by stopping/quiescing first.
- Models blocked states clearly instead of treating them as generic errors.
- Distinguishes `1:1 discrete` from `Mono downmix`.
- Distinguishes app/local proof from Dante/physical speaker proof.
