# Wave Relay Playback State Graph Agent Pack

This zip is a documentation-only handoff for another agent. Its purpose is to give that agent enough product, UI, audio-safety, and workflow context to design an excellent Playback State Machine Graph for Wave Relay.

The expected output from the other agent is documentation and design artifacts for the graph, not runtime code.

## Start Here

1. Read `CHATGPT_AGENT_PROMPT.md`.
2. Read `WAVE_RELAY_PRD_FOR_PLAYBACK_GRAPH.md`.
3. Read `TRANSPORT_UI_USE_CASES.md`.
4. Read `GRAPH_OUTPUT_REQUIREMENTS.md`.
5. Use `REFERENCE_MANIFEST.md` to decide which source references to inspect.

## Important Boundary

The graph may describe source packages, playlists, m3u playlists, Play/Pause/Stop, Seek, skip/back/forward, output-mode changes, volume changes, and device/output warnings. It must not imply that Wave Relay should add a custom transport, custom parser, custom decoder, callback file I/O, hidden SRC, hidden normalization, stereo downmix, network proof, or physical speaker proof automation.

## Pack Contents

- `CHATGPT_AGENT_PROMPT.md`: paste this into the other agent as the primary prompt.
- `WAVE_RELAY_PRD_FOR_PLAYBACK_GRAPH.md`: concise PRD focused on the graph task.
- `TRANSPORT_UI_USE_CASES.md`: use cases, controls, statuses, guards, and failure cases.
- `GRAPH_OUTPUT_REQUIREMENTS.md`: requested final output shape for the graph.
- `REFERENCE_MANIFEST.md`: list of included references and why they matter.
- `references/`: copied project references from the Wave Relay repo.

## Real-Time Impact

This pack is documentation only. It does not change Wave Relay runtime audio code, callback behavior, source lifetime, transport behavior, device selection, metering, or dependencies.
