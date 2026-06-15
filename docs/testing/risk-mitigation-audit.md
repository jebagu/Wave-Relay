# Risk And Mitigation Audit

This gate maps the work-package risk list to current controls, evidence, and stop conditions. It does not add product behavior or assign a release label.

Run:

```sh
scripts/run_risk_mitigation_audit.sh
```

Default artifacts:

- `docs/testing/risk-mitigation-artifacts/risk-mitigation-audit.md`
- `docs/testing/risk-mitigation-artifacts/risk-mitigation-summary.csv`
- `docs/testing/risk-mitigation-artifacts/release-gate-audit/`

## Evidence Sources

The runner first executes `scripts/run_release_gate_audit.sh`, which includes release-candidate hardening, production preflight, local qualification, full tests, fixture verification, realtime guardrail, Debug build, and Release build.

The audit then classifies each risk as:

- `controlled`: current tests, docs, registry entries, and guardrails cover the risk for the current product surface.
- `active-watch`: current controls prevent overclaiming, but stronger evidence is needed before a future proof lane can advance.
- `blocked-by-missing-runtime-proof`: runtime behavior is not enabled, so no audible release claim can be made yet.

## Current Expected Result

The expected current result is that risk controls are current, but the app remains not releasable as a basic user playback release. The remaining blockers are evidence and product-surface gaps, not a new callback-safety failure.

## Stop Conditions

- Any generated report assigns a public release label.
- Any risk is marked controlled without a registry, thread-map, test, or artifact basis.
- Any proof lane is promoted without matching manual/device evidence.
- Any new runtime audio behavior appears in this audit-only slice.
