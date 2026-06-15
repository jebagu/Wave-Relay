#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-$ROOT/docs/testing/risk-mitigation-artifacts}"
RELEASE_GATE_OUT="$OUT_DIR/release-gate-audit"
REPORT="$OUT_DIR/risk-mitigation-audit.md"
SUMMARY="$OUT_DIR/risk-mitigation-summary.csv"
TIMESTAMP="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"

mkdir -p "$OUT_DIR"

printf 'Running basic release-gate audit before risk-mitigation audit...\n'
"$ROOT/scripts/run_release_gate_audit.sh" "$RELEASE_GATE_OUT"

cat > "$REPORT" <<REPORT_EOF
# Wave Relay Risk And Mitigation Audit

Generated: $TIMESTAMP

## Scope

This audit maps the risks in docs/work-packages/wave-relay-implementation-work-package.md, section 15, to current controls, evidence, and remaining stop conditions.

The audit uses the nested release-gate bundle at:

- $RELEASE_GATE_OUT/basic-release-gate-audit.md
- $RELEASE_GATE_OUT/basic-release-gate-summary.csv

## Reuse Decision

- Feature: risk-and-mitigation evidence audit.
- Existing project pattern searched: risk list, release-gate audit, release-candidate hardening, production preflight, local qualification, realtime guardrail, audio surface registry, thread map, ADRs, validation diagnostics, playback tests, meter tests, metadata tests, and status tests.
- JUCE pattern searched: existing PositionableAudioSource, AudioBuffer, SmoothedValue, AudioFormatManager, AudioFormatReader, AudioSourcePlayer, and callback lifecycle usage only.
- Realtime library index terms searched: Decision: use, Decision: study, Decision: manual-review, Decision: avoid, CoreAudio, Dante, DVS, BlackHole, AudioTransportSource, BufferingAudioSource, SmoothedValue, AudioBuffer, SRC, bit-perfect, sidecar, metadata, parser, dependency, speaker proof, and release.
- Preferred approach: offline risk-control matrix using existing evidence, proof lanes, registry entries, thread ownership, and known blockers.
- Rejected approaches: changing runtime audio behavior, adding playback features, weakening proof lanes, adding dependencies, custom SRC, custom transport, custom CoreAudio backend, Dante automation, capture engine, or assigning a release label.
- Dependency/license status: existing JUCE dependency and Apple/macOS tools only; no new runtime, test, parser, capture, SRC, Dante, or reporting dependency.
- Callback reachability: no new app callback code.
- Preparation required outside callback: release-gate audit execution, risk classification, report generation, and manual evidence collection.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, parser work, networking, timing instrumentation, memory inspection, soak logging, and blocking waits.

## Overall Result

- Automated evidence bundle: pass.
- Risk-control status: active controls are documented and current.
- Release posture: not releasable as a basic user playback release.
- Public release label: not assigned.

The remaining risk is mostly product/evidence incompleteness, not a newly observed callback-safety failure.

## Risk Matrix

| Risk | Current status | Mitigation in force | Evidence | Remaining stop condition |
| --- | --- | --- | --- | --- |
| Codex implements custom audio infrastructure too early | controlled | Reuse Decision gate, hard-ban list, ADR requirement, registry updates. | AUD-001 through AUD-021, ADRs 0001-0012, release-gate audit. | Stop if a custom transport, SRC, decoder, capture engine, device backend, queue, or parameter system appears without approval. |
| Callback accidentally gains allocation, logging, file I/O, UI, or parsing | controlled | Realtime guardrail, callback-adjacent scans, thread map ownership, small slices. | check_rt_audio passes through nested audit; direct guardrail is expected before closeout. | Stop on any new callback-reachable allocation, lock, I/O, UI call, parser, device query, logging, or blocking wait. |
| Meters get mistaken for speaker proof | controlled | Proof lanes are separated and release labels remain unassigned. | Local qualification, production preflight, release-candidate hardening, release-gate audit. | Stop if Device-visible, Dante-visible, meter movement, or headless render evidence is promoted to Speaker-proven. |
| High-channel Core Audio count is inferred incorrectly | active-watch | Device status displays visible/active outputs; release-gate audit requires 32+ capture/route proof before readiness claims. | Device-visible evidence only; no Multichannel-ready claim. | Stop if high-channel readiness is claimed without stream/capture/route evidence. |
| Sample-rate mismatch silently changes speed or pitch | blocked-by-missing-runtime-proof | Status model marks SRC/not-bit-perfect; no custom SRC exists; mismatched-rate audible playback is blocked. | PlaybackStatusModel tests and release-gate audit. | Stop if runtime mismatched-rate playback is enabled without approved SRC/playback audit and output comparison. |
| Sidecar metadata silently changes production routing | controlled | Sidecars are read-only display data; routing non-mutation is tested. | MetadataSidecarTest, ValidationReportTest, AUD-014, thread map. | Stop if sidecar labels/remap fields mutate PlaybackPreparation, PlaybackEngine, routing, output mode, or device state without a new ADR and audit. |
| Parser/dependency licenses are unclear | controlled | JUCE JSON/XML and bounded flat YAML parser only; no external parser/image dependency. | AUD-014 and dependency notes; no vendored libsndfile/YAML/XML/parser dependency. | Stop if YAML/XML/libsndfile/image/SRC dependency is added without license review and ADR. |
| Late feature additions destabilize release | controlled | Phase 17, release-gate audit, and this audit are evidence-only; public label remains unassigned. | Release-candidate hardening, release-gate audit, this risk audit. | Stop if release-hardening work adds product behavior, hidden playback, capture, device selection, or proof inference. |

## Required Follow-Up Before Any Stronger Claim

- User-file playback workflow.
- Output-mode UI switch.
- Device-selection UI and non-callback device-change audit.
- UI smoke and responsiveness evidence.
- Local monitor human evidence before Local-ready.
- BlackHole 32/64 or equivalent capture before Multichannel-ready.
- DVS/Dante Controller route, clock, and subscription evidence before Dante-ready.
- Physical speaker or trusted capture identity proof plus soak before Speaker-proven.

## Stop Conditions

- Any generated report assigns a public release label.
- Any proof lane is promoted without its matching artifact.
- Any risk marked controlled without a current registry/thread-map/test basis.
- Any new runtime audio behavior appears in this audit-only slice.
REPORT_EOF

cat > "$SUMMARY" <<'CSV_EOF'
schema_version,risk_id,risk,current_status,mitigation_in_force,evidence,remaining_stop_condition
wave-relay-risk-mitigation-audit-v1,1,"Codex implements custom audio infrastructure too early",controlled,"Reuse Decision gate, hard-ban list, ADR requirement, registry updates.","AUD-001 through AUD-021, ADRs 0001-0012, release-gate audit.","Stop if custom transport, SRC, decoder, capture engine, device backend, queue, or parameter system appears without approval."
wave-relay-risk-mitigation-audit-v1,2,"Callback accidentally gains allocation, logging, file I/O, UI, or parsing",controlled,"Realtime guardrail, callback-adjacent scans, thread map ownership, small slices.","check_rt_audio passes through nested audit; direct guardrail is expected before closeout.","Stop on any new callback-reachable allocation, lock, I/O, UI call, parser, device query, logging, or blocking wait."
wave-relay-risk-mitigation-audit-v1,3,"Meters get mistaken for speaker proof",controlled,"Proof lanes are separated and release labels remain unassigned.","Local qualification, production preflight, release-candidate hardening, release-gate audit.","Stop if Device-visible, Dante-visible, meter movement, or headless render evidence is promoted to Speaker-proven."
wave-relay-risk-mitigation-audit-v1,4,"High-channel Core Audio count is inferred incorrectly",active-watch,"Device status displays visible/active outputs; release-gate audit requires 32+ capture/route proof before readiness claims.","Device-visible evidence only; no Multichannel-ready claim.","Stop if high-channel readiness is claimed without stream/capture/route evidence."
wave-relay-risk-mitigation-audit-v1,5,"Sample-rate mismatch silently changes speed or pitch",blocked-by-missing-runtime-proof,"Status model marks SRC/not-bit-perfect; no custom SRC exists; mismatched-rate audible playback is blocked.","PlaybackStatusModel tests and release-gate audit.","Stop if runtime mismatched-rate playback is enabled without approved SRC/playback audit and output comparison."
wave-relay-risk-mitigation-audit-v1,6,"Sidecar metadata silently changes production routing",controlled,"Sidecars are read-only display data; routing non-mutation is tested.","MetadataSidecarTest, ValidationReportTest, AUD-014, thread map.","Stop if sidecar labels/remap fields mutate PlaybackPreparation, PlaybackEngine, routing, output mode, or device state without a new ADR and audit."
wave-relay-risk-mitigation-audit-v1,7,"Parser/dependency licenses are unclear",controlled,"JUCE JSON/XML and bounded flat YAML parser only; no external parser/image dependency.","AUD-014 and dependency notes; no vendored libsndfile/YAML/XML/parser dependency.","Stop if YAML/XML/libsndfile/image/SRC dependency is added without license review and ADR."
wave-relay-risk-mitigation-audit-v1,8,"Late feature additions destabilize release",controlled,"Phase 17, release-gate audit, and this audit are evidence-only; public label remains unassigned.","Release-candidate hardening, release-gate audit, risk audit.","Stop if release-hardening work adds product behavior, hidden playback, capture, device selection, or proof inference."
CSV_EOF

printf 'Risk and mitigation audit report: %s\n' "$REPORT"
printf 'Risk and mitigation audit CSV: %s\n' "$SUMMARY"
