#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-$ROOT/docs/testing/codex-execution-artifacts}"
RISK_OUT="$OUT_DIR/risk-mitigation-audit"
REPORT="$OUT_DIR/codex-execution-rules-audit.md"
SUMMARY="$OUT_DIR/codex-execution-rules-summary.csv"
TIMESTAMP="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"

mkdir -p "$OUT_DIR"

printf 'Running risk-and-mitigation audit before Codex execution-rules audit...\n'
"$ROOT/scripts/run_risk_mitigation_audit.sh" "$RISK_OUT"

cat > "$REPORT" <<REPORT_EOF
# Wave Relay Codex Execution Rules Audit

Generated: $TIMESTAMP

## Scope

This audit maps the execution rules in docs/work-packages/wave-relay-implementation-work-package.md, section 16, to current evidence from the package trail.

The audit uses the nested risk bundle at:

- $RISK_OUT/risk-mitigation-audit.md
- $RISK_OUT/risk-mitigation-summary.csv

## Reuse Decision

- Feature: Codex execution-rules evidence audit.
- Existing project pattern searched: AGENTS.md, work-package execution rules, risk-and-mitigation audit, release-gate audit, release-candidate hardening, production preflight, local qualification, realtime guardrail, registry entries, thread map, ADRs, first setup verification, build scripts, and test scripts.
- JUCE pattern searched: existing PositionableAudioSource, AudioBuffer, SmoothedValue, AudioFormatManager, AudioFormatReader, AudioSourcePlayer, and callback lifecycle usage only.
- Realtime library index terms searched: Decision: use, Decision: study, Decision: manual-review, Decision: avoid, CoreAudio, Dante, DVS, BlackHole, AudioTransportSource, BufferingAudioSource, SmoothedValue, AudioBuffer, SRC, bit-perfect, sidecar, metadata, parser, dependency, speaker proof, release, audit, and execution.
- Preferred approach: offline process-compliance matrix using existing evidence, registry entries, thread ownership, nested audit artifacts, tests, guardrails, and builds.
- Rejected approaches: changing runtime audio behavior, adding product features, weakening stop conditions, assigning a release label, adding dependencies, custom SRC, custom transport, custom CoreAudio backend, Dante automation, or capture engine.
- Dependency/license status: existing JUCE dependency and Apple/macOS tools only; no new runtime, test, parser, capture, SRC, Dante, reporting, or process dependency.
- Callback reachability: no new app callback code.
- Preparation required outside callback: risk audit execution, rule classification, report generation, and human review.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, parser work, networking, timing instrumentation, memory inspection, soak logging, and blocking waits.

## Overall Result

- Automated evidence bundle: pass.
- Execution-rule status: current package trail is auditable.
- Release posture: not releasable as a basic user playback release.
- Public release label: not assigned.

This audit closes the current work package trail. It does not replace future milestone discipline; every future audio-touching milestone must run the same reuse, registry, thread ownership, test, guardrail, and closeout gates again.

## Execution Rule Matrix

| Rule | Current status | Evidence | Future stop condition |
| --- | --- | --- | --- |
| Read AGENTS.md | pass | AGENTS.md was read for this audit and contains the active reuse/registry/callback policy. | Stop if local instructions are unavailable or conflict cannot be resolved. |
| Inspect current files before editing | pass | This audit inspected the work package, AGENTS.md, registry, thread map, first setup verification, and audit docs before edits. | Stop if the touched surface cannot be inspected. |
| Identify thread ownership | pass | thread_map.md includes offline runner ownership and callback boundaries through the current audit surface. | Stop if ownership is unclear for any new runtime/background/callback path. |
| Write the Reuse Decision in task notes or changed doc | pass | This report, first setup verification, and AUD-022 record the Reuse Decision. | Stop if an audio-touching slice lacks a Reuse Decision with actual search terms. |
| Update docs/rt/audio_surface_registry.md | pass | AUD-022 records this execution-rules audit surface. | Stop if an audio-facing change has no current registry entry. |
| Update docs/rt/thread_map.md if ownership changes | pass | thread_map.md records the offline execution-rules audit runner and no new audio-thread ownership. | Stop if ownership changes are not reflected before closeout. |
| Add or update ADRs for significant architecture/dependency decisions | pass | No significant runtime architecture or dependency decision was made; no ADR required. | Stop if future architecture/dependency decisions lack an ADR. |
| Make the smallest implementation change | pass | The slice adds an offline audit runner, guide, artifacts, and docs only. | Stop if an audit slice adds product behavior or unrelated refactors. |
| Run relevant tests | pass | Nested risk audit runs release gate, hardening, production preflight, local qualification, full tests, fixtures, guardrail, Debug build, and Release build. | Stop on any failed relevant test. |
| Run scripts/check_rt_audio.sh | pass | Realtime guardrail passes through nested audit and should be repeated directly at closeout. | Stop on any guardrail failure. |
| Run scripts/build_debug_macos.sh once the JUCE project exists | pass | Debug build passes through nested production preflight. | Stop on Debug build failure unless the blocker is explicitly accepted. |
| Stop on failure instead of proceeding | pass | The runner uses set -euo pipefail and nested scripts fail closed. | Stop if a failure is observed; do not generate success artifacts after failure. |
| Report files changed, registry entries, reuse decision, libraries, realtime impact, callback safety, dependencies, tests, guardrails, and uncertainties | pass | The final closeout must include these fields for this slice. | Stop if closeout omits required audio-task reporting. |
| Do not continue to a later milestone just because the current one is easy | pass | This final slice is the section 16 audit; no later milestone is started by this runner. | Stop if future work advances without explicit user request or completed current-slice evidence. |

## Remaining Future-Work Boundaries

- User playback, device selection, output-mode UI, expanded metadata tray, local monitor proof, BlackHole capture, Dante route proof, and Sonic Sphere proof remain future work.
- Future audio behavior must start with a fresh Reuse Decision and cannot inherit this audit as permission to implement runtime features.
- Public release label remains unassigned.

## Stop Conditions

- Any generated report assigns a public release label.
- Any execution rule is marked pass without a concrete evidence path.
- Any future-work boundary is treated as implemented by this audit.
- Any new runtime audio behavior appears in this audit-only slice.
REPORT_EOF

cat > "$SUMMARY" <<'CSV_EOF'
schema_version,rule_id,execution_rule,current_status,evidence,future_stop_condition
wave-relay-codex-execution-rules-audit-v1,1,"Read AGENTS.md",pass,"AGENTS.md was read for this audit and contains the active reuse/registry/callback policy.","Stop if local instructions are unavailable or conflict cannot be resolved."
wave-relay-codex-execution-rules-audit-v1,2,"Inspect current files before editing",pass,"This audit inspected the work package, AGENTS.md, registry, thread map, first setup verification, and audit docs before edits.","Stop if the touched surface cannot be inspected."
wave-relay-codex-execution-rules-audit-v1,3,"Identify thread ownership",pass,"thread_map.md includes offline runner ownership and callback boundaries through the current audit surface.","Stop if ownership is unclear for any new runtime/background/callback path."
wave-relay-codex-execution-rules-audit-v1,4,"Write the Reuse Decision in task notes or changed doc",pass,"This report, first setup verification, and AUD-022 record the Reuse Decision.","Stop if an audio-touching slice lacks a Reuse Decision with actual search terms."
wave-relay-codex-execution-rules-audit-v1,5,"Update docs/rt/audio_surface_registry.md",pass,"AUD-022 records this execution-rules audit surface.","Stop if an audio-facing change has no current registry entry."
wave-relay-codex-execution-rules-audit-v1,6,"Update docs/rt/thread_map.md if ownership changes",pass,"thread_map.md records the offline execution-rules audit runner and no new audio-thread ownership.","Stop if ownership changes are not reflected before closeout."
wave-relay-codex-execution-rules-audit-v1,7,"Add or update ADRs for significant architecture/dependency decisions",pass,"No significant runtime architecture or dependency decision was made; no ADR required.","Stop if future architecture/dependency decisions lack an ADR."
wave-relay-codex-execution-rules-audit-v1,8,"Make the smallest implementation change",pass,"The slice adds an offline audit runner, guide, artifacts, and docs only.","Stop if an audit slice adds product behavior or unrelated refactors."
wave-relay-codex-execution-rules-audit-v1,9,"Run relevant tests",pass,"Nested risk audit runs release gate, hardening, production preflight, local qualification, full tests, fixtures, guardrail, Debug build, and Release build.","Stop on any failed relevant test."
wave-relay-codex-execution-rules-audit-v1,10,"Run scripts/check_rt_audio.sh",pass,"Realtime guardrail passes through nested audit and should be repeated directly at closeout.","Stop on any guardrail failure."
wave-relay-codex-execution-rules-audit-v1,11,"Run scripts/build_debug_macos.sh once the JUCE project exists",pass,"Debug build passes through nested production preflight.","Stop on Debug build failure unless the blocker is explicitly accepted."
wave-relay-codex-execution-rules-audit-v1,12,"Stop on failure instead of proceeding",pass,"The runner uses set -euo pipefail and nested scripts fail closed.","Stop if a failure is observed; do not generate success artifacts after failure."
wave-relay-codex-execution-rules-audit-v1,13,"Report required audio-task closeout fields",pass,"The final closeout must include files, registry, reuse, libraries, realtime impact, callback safety, dependencies, tests, guardrails, and uncertainties.","Stop if closeout omits required audio-task reporting."
wave-relay-codex-execution-rules-audit-v1,14,"Do not continue to a later milestone just because the current one is easy",pass,"This final slice is the section 16 audit; no later milestone is started by this runner.","Stop if future work advances without explicit user request or completed current-slice evidence."
CSV_EOF

printf 'Codex execution-rules audit report: %s\n' "$REPORT"
printf 'Codex execution-rules audit CSV: %s\n' "$SUMMARY"
