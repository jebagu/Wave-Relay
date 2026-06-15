#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-$ROOT/docs/testing/release-gate-artifacts}"
HARDENING_OUT="$OUT_DIR/release-candidate-hardening"
REPORT="$OUT_DIR/basic-release-gate-audit.md"
SUMMARY="$OUT_DIR/basic-release-gate-summary.csv"
TIMESTAMP="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"

mkdir -p "$OUT_DIR"

printf 'Running release-candidate hardening bundle before release-gate audit...\n'
"$ROOT/scripts/run_release_candidate_hardening.sh" "$HARDENING_OUT"

cat > "$REPORT" <<REPORT_EOF
# Wave Relay Basic Release Gate Audit

Generated: $TIMESTAMP

## Scope

This audit maps the release gates in \`docs/work-packages/wave-relay-implementation-work-package.md\`, section 13, to the current evidence bundle.

The audit uses the nested hardening run at:

- \`$HARDENING_OUT/release-candidate-hardening-report.md\`
- \`$HARDENING_OUT/release-candidate-summary.csv\`

## Reuse Decision

- Feature: basic release-gate evidence audit.
- Existing project pattern searched: release-candidate hardening, production preflight, local qualification, validation report diagnostics, source validation tests, playback engine tests, meter tests, status model tests, audio surface registry, and thread map.
- JUCE pattern searched: existing \`PositionableAudioSource\`, \`AudioBuffer\`, \`SmoothedValue\`, \`AudioFormatManager\`, \`AudioFormatReader\`, \`AudioSourcePlayer\`, and callback lifecycle usage only.
- Realtime library index terms searched: \`Decision: use\`, \`Decision: study\`, \`Decision: manual-review\`, \`Decision: avoid\`, \`CoreAudio\`, \`Dante\`, \`DVS\`, \`BlackHole\`, \`AudioTransportSource\`, \`BufferingAudioSource\`, \`SmoothedValue\`, \`AudioBuffer\`, \`SRC\`, \`bit-perfect\`, \`soak\`, and \`release\`.
- Preferred approach: offline evidence matrix using existing tests, scripts, generated artifacts, registry entries, and known manual gates.
- Rejected approaches: adding playback behavior, adding UI file loading, adding device-selection UI, adding a capture engine, assigning a release label, custom SRC, custom transport, custom device backend, or hidden production-proof inference.
- Dependency/license status: existing JUCE dependency and Apple/macOS tools only; no new runtime, test, capture, SRC, Dante, or reporting dependency.
- Callback reachability: no new app callback code.
- Preparation required outside callback: hardening run, report generation, release-gate classification, and manual evidence collection.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, parser work, networking, timing instrumentation, memory inspection, soak logging, and blocking waits.

## Overall Result

- Automated evidence bundle: pass.
- Release-gate status: not releasable as a basic user playback release.
- Candidate evidence label: \`Headless-buffer-proven\`.
- Public release label: not assigned.

The blocker is not callback safety. The blocker is missing user-facing playback flow and manual/device proof: no UI file loader, no runtime user-file playback, no output-mode UI switch, no device-selection UI, no local monitor evidence attached to this audit, no BlackHole capture, no DVS/Dante route export, and no Sonic Sphere physical proof.

## Gate Matrix

| Gate | Status | Proof lane | Current evidence | Missing before release claim |
| --- | --- | --- | --- | --- |
| Mono WAV plays through built-in output | blocked | Headless-buffer-proven | Mono monitor render path is covered in memory. | UI file loader/runtime playback and dated built-in/headphone human monitor note. |
| Stereo WAV plays through mono downmix | partial | Headless-buffer-proven | Mono downmix accepts multi-channel prepared sources in tests. | User-file playback path and human monitor evidence. |
| Multichannel WAV plays through mono downmix | partial | Headless-buffer-proven | Mono downmix includes readable channels in tests. | User-file playback path and human monitor evidence. |
| 32-channel WAV plays 1:1 to a 32+ Core Audio device | partial | Render-proven | 32-channel 1:1 routing is covered in memory. | 32+ output device capture or physical route evidence. |
| Source wider than 32 channels ignores above-32 in 1:1 and warns | pass | Unit-proven | Source validation and playback engine tests cover above-32 behavior and warnings. | UI smoke before user-facing claim. |
| Source wider than 32 channels contributes all readable channels to mono downmix when safe | pass | Headless-buffer-proven | Mono headless acceptance covers above-32 contribution. | Human monitor evidence before local-ready claim. |
| 32-file multi-mono folder plays 1:1 to a 32+ channel device | blocked | Fixture-proven validation only | Multi-mono validation/preparation is modeled and tested. | Runtime file playback plus 32+ capture/physical route evidence. |
| Mixed bit-depth multi-mono folders are rejected | pass | Fixture-proven | Source validation and fixture verification reject unsupported mixed sets. | None for validation claim. |
| Mismatched sample counts are rejected for 1:1 | pass | Fixture-proven | Source validation and fixture verification reject mismatched sample counts. | None for validation claim. |
| 32-channel meter is always visible | partial | Unit-proven | Meter handoff/model/UI text path exists and tests cover visibility model. | Human UI smoke. |
| Mono downmix meter is always visible | partial | Unit-proven | Meter handoff/model/UI text path exists and tests cover visibility model. | Human UI smoke. |
| Any Core Audio output device can be selected | blocked | none | Device visibility is displayed for the current device. | Device-selection UI and non-callback device-change audit. |
| Output channel count is visible | pass | Device-visible | Device status model and current app UI show visible and active output counts. | Human UI smoke for final release claim. |
| Insufficient output channels block 1:1 | pass | Headless-buffer-proven | Playback engine tests cover insufficient active output capacity and silence publication. | None for headless claim. |
| Volume works with smoothing | pass | Render-proven | JUCE \`SmoothedValue\` master gain tests cover ramped output. | Human UI smoke for slider behavior. |
| Bit-perfect status is accurate | pass | Unit-proven | Playback status model tests cover unity 1:1, mono, SRC, and non-unity volume states. | Runtime playback proof before user release claim. |
| Sample-rate mismatch does not block playback solely due to mismatch | partial | Unit-proven | Status model separates mismatch from hard validation failure. | Approved runtime SRC/playback path before audible claim. |
| SRC/not-bit-perfect status is visible when rates differ | pass | Unit-proven | Playback status model tests cover SRC ON and SRC unavailable states. | Human UI smoke for final release claim. |
| Mismatched-rate playback does not run at wrong speed or pitch | blocked | none | No runtime user-file playback path is enabled. | Approved runtime playback/SRC path and output comparison evidence. |
| No dedicated custom SRC is required in basic release | pass | Audit-proven | No custom SRC dependency or implementation exists. | Reaudit if playback/SRC is added. |
| Sidecar metadata displays read-only | partial | Unit-proven | Metadata sidecar parser and summary tests cover display-only behavior. | User source selection and UI smoke. |
| Album art placeholder displays | partial | Unit-proven | Metadata sidecar tests cover missing art placeholder behavior. | UI smoke with source workflow. |
| Expanded metadata tray displays full sidecar details | blocked | none | Current UI has a metadata panel, not an expanded metadata tray. | Implement and audit a tray outside callback. |
| Callback passes guardrails | pass | Audit-proven | Realtime guardrail passes through hardening bundle and direct scanner. | Repeat before any release label. |
| UI stays responsive during load/playback | blocked | none | No broad user load/playback workflow exists yet. | UI workflow, responsiveness test, and manual smoke. |
| Unsupported sources fail clearly and do not crash | pass | Fixture-proven | Source validation and invalid fixture tests cover clear failures. | UI source workflow smoke before final release claim. |

## Stop Conditions

- Do not assign \`Local-ready\`: local monitor evidence is not attached.
- Do not assign \`Multichannel-ready\`: BlackHole or equivalent capture evidence is not attached.
- Do not assign \`Dante-ready\`: DVS/Dante Controller route and clock evidence is not attached.
- Do not assign \`Speaker-proven\`: physical speaker or trusted capture identity proof plus soak evidence is not attached.
- Do not call this a basic user playback release while file loading, runtime playback, output-mode switching, and device selection are absent.

## Human Verification

1. Run this script.
2. Open this report.
3. Confirm the public release label remains unassigned.
4. Confirm every blocked gate maps to a missing concrete artifact rather than to an inferred proof.
5. Attach manual evidence only in the matching proof lane.
REPORT_EOF

cat > "$SUMMARY" <<'CSV_EOF'
schema_version,gate_id,release_gate,status,proof_lane,current_evidence,missing_before_release_claim
wave-relay-basic-release-gate-audit-v1,1,"Mono WAV plays through built-in output",blocked,Headless-buffer-proven,"Mono monitor render path is covered in memory.","UI file loader/runtime playback and dated built-in/headphone human monitor note."
wave-relay-basic-release-gate-audit-v1,2,"Stereo WAV plays through mono downmix",partial,Headless-buffer-proven,"Mono downmix accepts multi-channel prepared sources in tests.","User-file playback path and human monitor evidence."
wave-relay-basic-release-gate-audit-v1,3,"Multichannel WAV plays through mono downmix",partial,Headless-buffer-proven,"Mono downmix includes readable channels in tests.","User-file playback path and human monitor evidence."
wave-relay-basic-release-gate-audit-v1,4,"32-channel WAV plays 1:1 to a 32+ Core Audio device",partial,Render-proven,"32-channel 1:1 routing is covered in memory.","32+ output device capture or physical route evidence."
wave-relay-basic-release-gate-audit-v1,5,"Source wider than 32 channels ignores above-32 in 1:1 and warns",pass,Unit-proven,"Source validation and playback engine tests cover above-32 behavior and warnings.","UI smoke before user-facing claim."
wave-relay-basic-release-gate-audit-v1,6,"Source wider than 32 channels contributes all readable channels to mono downmix when safe",pass,Headless-buffer-proven,"Mono headless acceptance covers above-32 contribution.","Human monitor evidence before local-ready claim."
wave-relay-basic-release-gate-audit-v1,7,"32-file multi-mono folder plays 1:1 to a 32+ channel device",blocked,"Fixture-proven validation only","Multi-mono validation/preparation is modeled and tested.","Runtime file playback plus 32+ capture/physical route evidence."
wave-relay-basic-release-gate-audit-v1,8,"Mixed bit-depth multi-mono folders are rejected",pass,Fixture-proven,"Source validation and fixture verification reject unsupported mixed sets.","None for validation claim."
wave-relay-basic-release-gate-audit-v1,9,"Mismatched sample counts are rejected for 1:1",pass,Fixture-proven,"Source validation and fixture verification reject mismatched sample counts.","None for validation claim."
wave-relay-basic-release-gate-audit-v1,10,"32-channel meter is always visible",partial,Unit-proven,"Meter handoff/model/UI text path exists and tests cover visibility model.","Human UI smoke."
wave-relay-basic-release-gate-audit-v1,11,"Mono downmix meter is always visible",partial,Unit-proven,"Meter handoff/model/UI text path exists and tests cover visibility model.","Human UI smoke."
wave-relay-basic-release-gate-audit-v1,12,"Any Core Audio output device can be selected",blocked,none,"Device visibility is displayed for the current device.","Device-selection UI and non-callback device-change audit."
wave-relay-basic-release-gate-audit-v1,13,"Output channel count is visible",pass,Device-visible,"Device status model and current app UI show visible and active output counts.","Human UI smoke for final release claim."
wave-relay-basic-release-gate-audit-v1,14,"Insufficient output channels block 1:1",pass,Headless-buffer-proven,"Playback engine tests cover insufficient active output capacity and silence publication.","None for headless claim."
wave-relay-basic-release-gate-audit-v1,15,"Volume works with smoothing",pass,Render-proven,"JUCE SmoothedValue master gain tests cover ramped output.","Human UI smoke for slider behavior."
wave-relay-basic-release-gate-audit-v1,16,"Bit-perfect status is accurate",pass,Unit-proven,"Playback status model tests cover unity 1:1, mono, SRC, and non-unity volume states.","Runtime playback proof before user release claim."
wave-relay-basic-release-gate-audit-v1,17,"Sample-rate mismatch does not block playback solely due to mismatch",partial,Unit-proven,"Status model separates mismatch from hard validation failure.","Approved runtime SRC/playback path before audible claim."
wave-relay-basic-release-gate-audit-v1,18,"SRC/not-bit-perfect status is visible when rates differ",pass,Unit-proven,"Playback status model tests cover SRC ON and SRC unavailable states.","Human UI smoke for final release claim."
wave-relay-basic-release-gate-audit-v1,19,"Mismatched-rate playback does not run at wrong speed or pitch",blocked,none,"No runtime user-file playback path is enabled.","Approved runtime playback/SRC path and output comparison evidence."
wave-relay-basic-release-gate-audit-v1,20,"No dedicated custom SRC is required in basic release",pass,Audit-proven,"No custom SRC dependency or implementation exists.","Reaudit if playback/SRC is added."
wave-relay-basic-release-gate-audit-v1,21,"Sidecar metadata displays read-only",partial,Unit-proven,"Metadata sidecar parser and summary tests cover display-only behavior.","User source selection and UI smoke."
wave-relay-basic-release-gate-audit-v1,22,"Album art placeholder displays",partial,Unit-proven,"Metadata sidecar tests cover missing art placeholder behavior.","UI smoke with source workflow."
wave-relay-basic-release-gate-audit-v1,23,"Expanded metadata tray displays full sidecar details",blocked,none,"Current UI has a metadata panel, not an expanded metadata tray.","Implement and audit a tray outside callback."
wave-relay-basic-release-gate-audit-v1,24,"Callback passes guardrails",pass,Audit-proven,"Realtime guardrail passes through hardening bundle and direct scanner.","Repeat before any release label."
wave-relay-basic-release-gate-audit-v1,25,"UI stays responsive during load/playback",blocked,none,"No broad user load/playback workflow exists yet.","UI workflow, responsiveness test, and manual smoke."
wave-relay-basic-release-gate-audit-v1,26,"Unsupported sources fail clearly and do not crash",pass,Fixture-proven,"Source validation and invalid fixture tests cover clear failures.","UI source workflow smoke before final release claim."
CSV_EOF

printf 'Basic release gate audit report: %s\n' "$REPORT"
printf 'Basic release gate audit CSV: %s\n' "$SUMMARY"
