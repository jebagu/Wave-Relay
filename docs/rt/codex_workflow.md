# Codex Audio Workflow

Use this flow for every task that touches audio behavior, callback code, DSP, threading, parameters, meters, file loading, or background analysis.

## Standard Flow

1. Inspect before editing.
2. Identify thread ownership.
3. Write a Reuse Decision.
4. Write a real-time impact note.
5. Update `docs/rt/audio_surface_registry.md`.
6. Update `docs/rt/thread_map.md` if ownership changes.
7. Implement the smallest possible change.
8. Build.
9. Run guardrails.
10. Summarize changes and risk.

## Playback State Graph Compliance

For any task touching playback state, transport controls, source lifecycle,
output mode, playlist navigation, seek, or playback/status labels, include a
Playback State Graph Compliance Note before implementation and in the final
response.

The note must reference:

- canonical graph: `docs/rt/playback_state_graph.md`
- machine-readable contract: `docs/rt/playback_state_graph_contract.yaml`
- ADR: `docs/rt/adr/0019-playback-state-graph-contract.md`
- guardrail: `scripts/check_playback_state_graph_contract.py`

The note must state whether the change conforms to the graph, whether graph or
contract files changed, whether tests/guardrails changed, and why no realtime
callback behavior was introduced.

The graph is a UI/background state contract only. Source selection, validation,
playlist/m3u parsing, metadata, decode/preparation, seek/reset, source
replacement, output-mode selection, warning formatting, and proof-label
decisions remain outside the audio callback.

Run `scripts/check_playback_state_graph_contract.py`, `scripts/run_tests.sh`,
and `scripts/check_rt_audio.sh` before closing state-related work.

## Requirements

- Start from the current repository state, not assumptions.
- Keep audio callback changes thin and reviewable.
- Keep real-time code in `Source/rt` once that folder exists.
- Keep UI, background, and audio ownership separate.
- Do not add product features during infrastructure or safety tasks.
- Do not refactor existing code unless the task explicitly requires it.
- Prefer small commits with one clear purpose.

## Final Response Checklist

Every final response for an audio-related task must state:

- Files changed.
- Registry entries added or updated.
- Reuse Decision summary.
- Playback State Graph Compliance Note, if playback state, transport controls, source lifecycle, output mode, playlist navigation, seek, or playback/status labels were touched.
- Real-time impact.
- Build result.
- Real-time guardrail result.
- Uncertainty or anything not verified.
