# Reference Manifest

The zip contains generated handoff docs plus copied project references under `references/`.

## Generated Handoff Docs

- `README.md`: pack overview.
- `CHATGPT_AGENT_PROMPT.md`: primary prompt to paste into another agent.
- `WAVE_RELAY_PRD_FOR_PLAYBACK_GRAPH.md`: graph-focused PRD.
- `TRANSPORT_UI_USE_CASES.md`: detailed use cases and controls.
- `GRAPH_OUTPUT_REQUIREMENTS.md`: required output format for the other agent.
- `REFERENCE_MANIFEST.md`: this file.

## Copied Project References

### Product And Roadmap

- `references/original-wave-relay-prd-juce-src-roadmap.md`
  - Full original PRD/roadmap source from the repo.
- `references/wave-relay-user-playback-feature-batch.md`
  - Product feature batch describing user playback workflow, boundaries, and milestone expectations.
- `references/wave-relay-implementation-work-package.md`
  - Broader implementation work package and milestone history.

### Runtime And UI Constraints

- `references/source-ui-readme.md`
  - Current UI/background ownership and allowed UI work.
- `references/source-rt-readme.md`
  - Current realtime path and callback restrictions.
- `references/thread-map.md`
  - Current UI/audio/background thread ownership.
- `references/realtime-contract.md`
  - General realtime callback contract.
- `references/audio-surface-registry.md`
  - Full audio surface inventory.

### Key ADRs

- `references/adr-0014-prepared-memory-source-handoff-audit.md`
  - Approved callback source shape.
- `references/adr-0015-runtime-decoded-memory-source-connection.md`
  - Runtime decoded-memory source connection.
- `references/adr-0016-quiesced-memory-source-transport-controls.md`
  - Play/Pause/Stop/Seek safety.
- `references/adr-0017-explicit-output-mode-ui.md`
  - `1:1 discrete` vs `Mono downmix`.
- `references/adr-0018-playback-progress-and-flexible-channel-token-import.md`
  - Progress-following seek and flexible `CH###` import.

### Testing And Evidence

- `references/gate8-runtime-transport-controls-artifacts.md`
  - Existing transport-control evidence.
- `references/playback-ux-fix-artifacts.md`
  - Progress/seek UX evidence.
- `references/gate10-gate11-output-mode-ui-artifacts.md`
  - Output-mode UI evidence.
- `references/wave-relay-objective-audio-test-gate-plan.md`
  - Objective gate expectations.

## Suggested Reading Order For The Other Agent

1. `CHATGPT_AGENT_PROMPT.md`
2. `WAVE_RELAY_PRD_FOR_PLAYBACK_GRAPH.md`
3. `TRANSPORT_UI_USE_CASES.md`
4. `GRAPH_OUTPUT_REQUIREMENTS.md`
5. `references/wave-relay-user-playback-feature-batch.md`
6. `references/adr-0016-quiesced-memory-source-transport-controls.md`
7. `references/adr-0017-explicit-output-mode-ui.md`
8. `references/adr-0018-playback-progress-and-flexible-channel-token-import.md`
9. `references/source-ui-readme.md`
10. `references/source-rt-readme.md`
