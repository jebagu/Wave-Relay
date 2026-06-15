# Basic Release Gate Audit

This gate maps the work-package release checklist to current evidence and explicit gaps. It does not assign a public release label.

Run:

```sh
scripts/run_release_gate_audit.sh
```

Default artifacts:

- `docs/testing/release-gate-artifacts/basic-release-gate-audit.md`
- `docs/testing/release-gate-artifacts/basic-release-gate-summary.csv`
- `docs/testing/release-gate-artifacts/release-candidate-hardening/`

## Evidence Sources

The runner first executes `scripts/run_release_candidate_hardening.sh`, which includes production preflight, local qualification, full tests, fixture verification, realtime guardrail, Debug build, and Release build.

The audit then classifies each basic release gate as:

- `pass`: current evidence proves the gate for the stated proof lane.
- `partial`: current evidence proves a lower lane, but release still needs a UI, device, or manual artifact.
- `blocked`: current product surface is missing or an external proof gate has not been run.

## Release Label Rules

The audit keeps the public release label unassigned. It may reference `Headless-buffer-proven` for in-memory evidence, but it must not claim:

- `Local-ready` without a dated local monitor human test.
- `Multichannel-ready` without BlackHole 32/64 or equivalent capture proof.
- `Dante-ready` without DVS/Dante Controller route and clock evidence.
- `Speaker-proven` without physical speaker or trusted capture identity proof plus soak.

## Current Expected Result

The expected current result is not releasable as a basic user playback release because the app still has no UI file loader, no runtime user-file playback, no output-mode UI switch, no device-selection UI, no expanded metadata tray, and no attached local/virtual/Dante/physical proof.

This is not a callback-safety failure. It is an evidence-boundary result.

## Stop Conditions

- Any generated audit assigns a public release label.
- Any blocked gate is treated as pass without matching evidence.
- Any proof lane is promoted from headless/unit evidence to device or speaker proof.
- Any new runtime audio behavior appears in this audit-only slice.
