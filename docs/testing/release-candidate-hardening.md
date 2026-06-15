# Release Candidate Hardening

This gate collects release-candidate evidence without adding product features.

Run:

```sh
scripts/run_release_candidate_hardening.sh
```

Default artifacts:

- `docs/testing/release-candidate-artifacts/release-candidate-hardening-report.md`
- `docs/testing/release-candidate-artifacts/release-candidate-summary.csv`
- `docs/testing/release-candidate-artifacts/production-preflight/`

## Automated Evidence

The runner executes production preflight, which includes local qualification, full test suite, fixture verification, realtime guardrail, Debug build, and Release build. The full suite includes `PlaybackEngineHardeningTest`, which reports average render time and resident memory observations for existing prepared-source callback paths.

## Release Label Rules

The hardening runner does not assign a public release label. It may report `Headless-buffer-proven` for automated in-memory evidence only.

Do not claim:

- `Local-ready` without a human local monitor test.
- `Multichannel-ready` without BlackHole 32/64 or equivalent capture.
- `Dante-ready` without DVS/Dante Controller route and clock evidence.
- `Speaker-proven` without physical speaker or trusted capture identity proof plus soak.

## Known Manual Gaps

- UI smoke must be performed by a human against the built app.
- Device disconnect/reconnect requires hardware or virtual-device availability.
- Long-duration local app soak remains unavailable while user-file playback and transport UI are not enabled.
- DVS/Dante/Sonic Sphere production gates remain manual.

## Stop Conditions

- Any build, fixture, test, or guardrail failure.
- Any unresolved callback-safety uncertainty.
- Any unreviewed dependency/license issue.
- Any generated report claiming a stronger proof lane than the attached evidence supports.
