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
- Real-time impact.
- Build result.
- Real-time guardrail result.
- Uncertainty or anything not verified.
