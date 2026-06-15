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
- Rejected approaches: adding new runtime behavior from the audit script, adding a capture engine, assigning a release label, custom SRC, custom transport, custom device backend, or hidden production-proof inference.
- Dependency/license status: existing JUCE dependency and Apple/macOS tools only; no new runtime, test, capture, SRC, Dante, or reporting dependency.
- Callback reachability: no new app callback code.
- Preparation required outside callback: hardening run, report generation, release-gate classification, and manual evidence collection.
- Operations forbidden in callback: allocation, locks, file I/O, logging, UI calls, device enumeration, report generation, parser work, networking, timing instrumentation, memory inspection, soak logging, and blocking waits.

## Overall Result

- Automated evidence bundle: pass.
- Release-gate status: not releasable as a device-qualified basic user playback release.
- Candidate evidence label: \`Headless-buffer-proven\` plus \`User-workflow-smoke-proven\` when \`docs/testing/user-workflow-smoke.md\` is present; \`Local-monitor-human-reported\` when \`docs/testing/local-monitor-proof.md\` is present.
- Public release label: not assigned.

The blocker is not callback safety or the basic user workflow. Local mono-monitor evidence may be attached as a human-reported proof lane, but a device-qualified release still requires complete device/build/source details, no BlackHole/equivalent virtual capture is attached, no DVS/Dante route export is attached, and no Sonic Sphere physical proof is attached.

## Gate Matrix

| Gate | Status | Proof lane | Current evidence | Missing before release claim |
| --- | --- | --- | --- | --- |
| Mono WAV plays through built-in output | partial | Headless-buffer-proven + User-workflow-smoke-proven + Local-monitor-human-reported | Mono monitor render path is covered in memory, the current GUI can open/prepare/play user files, and a human reported the prompted local mono monitor workflow was ok. | Exact output device, active app build, and source/mode details before release labeling. |
| Stereo WAV plays through mono downmix | partial | Headless-buffer-proven + User-workflow-smoke-proven | Mono downmix accepts multi-channel prepared sources in tests, and the current GUI can open/prepare/play user files. | Dated mono-monitor human evidence. |
| Multichannel WAV plays through mono downmix | partial | Headless-buffer-proven + User-workflow-smoke-proven | Mono downmix includes readable channels in tests, and the current GUI can open/prepare/play user files. | Dated mono-monitor human evidence. |
| 32-channel WAV plays 1:1 to a 32+ Core Audio device | partial | Render-proven | 32-channel 1:1 routing is covered in memory. | 32+ output device capture or physical route evidence. |
| Source wider than 32 channels ignores above-32 in 1:1 and warns | pass | Unit-proven | Source validation and playback engine tests cover above-32 behavior and warnings. | UI smoke before user-facing claim. |
| Source wider than 32 channels contributes all readable channels to mono downmix when safe | pass | Headless-buffer-proven | Mono headless acceptance covers above-32 contribution. | Human monitor evidence before local-ready claim. |
| 32-file multi-mono folder plays 1:1 to a 32+ channel device | partial | Fixture/runtime-preparation-proven | Multi-mono validation, preparation, runtime handoff, and partial 1:1 playback are modeled and tested. | 32+ virtual capture or physical route evidence. |
| Mixed bit-depth multi-mono folders are rejected | pass | Fixture-proven | Source validation and fixture verification reject unsupported mixed sets. | None for validation claim. |
| Mismatched sample counts are rejected for 1:1 | pass | Fixture-proven | Source validation and fixture verification reject mismatched sample counts. | None for validation claim. |
| 32-channel meter is always visible | pass | Unit-proven + Human-smoke-observed | Meter handoff/model/UI text path exists, tests cover visibility model, and the U9 smoke observed the program meter. | None for UI visibility claim. |
| Mono downmix meter is always visible | pass | Unit-proven + Human-smoke-observed | Meter handoff/model/UI text path exists, tests cover visibility model, and the U9 smoke observed the mono meter text. | None for UI visibility claim. |
| Any Core Audio output device can be selected | partial | UI/model-proven | Device selection UI and non-callback device-change policy exist. | Human device-switch pass for final release claim. |
| Output channel count is visible | pass | Device-visible + Human-smoke-observed | Device status model and current app UI show visible and active output counts; U9 smoke observed current output facts. | None for visibility claim. |
| Insufficient output channels block 1:1 | pass | Headless-buffer-proven | Playback engine tests cover insufficient active output capacity and silence publication. | None for headless claim. |
| Volume works with smoothing | pass | Render-proven | JUCE \`SmoothedValue\` master gain tests cover ramped output. | Human UI smoke for slider behavior. |
| Bit-perfect status is accurate | pass | Unit-proven | Playback status model tests cover unity 1:1, mono, SRC, and non-unity volume states. | Runtime playback proof before user release claim. |
| Sample-rate mismatch does not block playback solely due to mismatch | partial | Unit-proven | Status model separates mismatch from hard validation failure. | Approved runtime SRC/playback path before audible claim. |
| SRC/not-bit-perfect status is visible when rates differ | pass | Unit-proven | Playback status model tests cover SRC ON and SRC unavailable states. | Human UI smoke for final release claim. |
| Mismatched-rate playback does not run at wrong speed or pitch | blocked | Policy-proven | Runtime user-file preparation exists, but SRC-unavailable policy blocks mismatched-rate playback instead of allowing wrong-speed output. | Approved SRC path and output comparison evidence before audible mismatch playback. |
| No dedicated custom SRC is required in basic release | pass | Audit-proven | No custom SRC dependency or implementation exists. | Reaudit if playback/SRC is added. |
| Sidecar metadata displays read-only | pass | Unit-proven + Human-smoke-observed | Metadata sidecar parser and summary tests cover display-only behavior; U9 smoke observed JSON metadata in the GUI. | None for display-only claim. |
| Album art placeholder displays | pass | Unit-proven + Human-smoke-observed | Metadata sidecar tests cover missing art placeholder behavior; U9 smoke observed the placeholder. | None for placeholder claim. |
| Expanded metadata tray displays full sidecar details | partial | UI/model-proven | Diagnostics tab has metadata detail and tests cover sidecar fields. | Human diagnostics-tab pass for final release claim. |
| Callback passes guardrails | pass | Audit-proven | Realtime guardrail passes through hardening bundle and direct scanner. | Repeat before any release label. |
| UI stays responsive during load/playback | partial | Human-smoke-observed | U9 smoke recorded successful source open/playback workflow without crash. | Longer soak or automated UI responsiveness timing before stronger release claim. |
| Unsupported sources fail clearly and do not crash | pass | Fixture-proven + Workflow-proven | Source validation, invalid fixture tests, and PlaybackWorkflowStateMachineTest cover clear failures and rejected Play/seek from InvalidSource. | Human invalid-source GUI pass before final release claim. |

## Stop Conditions

- Do not assign \`Local-ready\` as a public release label until local monitor evidence includes exact output device, active app build, source file, output mode, expected audible result, and observed result.
- Do not assign \`Multichannel-ready\`: BlackHole or equivalent capture evidence is not attached.
- Do not assign \`Dante-ready\`: DVS/Dante Controller route and clock evidence is not attached.
- Do not assign \`Speaker-proven\`: physical speaker or trusted capture identity proof plus soak evidence is not attached.
- Do not call this a device-qualified basic release until local monitor evidence, optional virtual-device capture evidence, and required human device-switch/report checks are attached.

## Human Verification

1. Run this script.
2. Open this report.
3. Confirm the public release label remains unassigned.
4. Confirm every blocked gate maps to a missing concrete artifact rather than to an inferred proof.
5. Attach manual evidence only in the matching proof lane.
REPORT_EOF

cat > "$SUMMARY" <<'CSV_EOF'
schema_version,gate_id,release_gate,status,proof_lane,current_evidence,missing_before_release_claim
wave-relay-basic-release-gate-audit-v1,1,"Mono WAV plays through built-in output",partial,"Headless-buffer-proven + User-workflow-smoke-proven + Local-monitor-human-reported","Mono monitor render path is covered in memory, the current GUI can open/prepare/play user files, and a human reported the prompted local mono monitor workflow was ok.","Exact output device, active app build, and source/mode details before release labeling."
wave-relay-basic-release-gate-audit-v1,2,"Stereo WAV plays through mono downmix",partial,"Headless-buffer-proven + User-workflow-smoke-proven","Mono downmix accepts multi-channel prepared sources in tests, and the current GUI can open/prepare/play user files.","Dated mono-monitor human evidence."
wave-relay-basic-release-gate-audit-v1,3,"Multichannel WAV plays through mono downmix",partial,"Headless-buffer-proven + User-workflow-smoke-proven","Mono downmix includes readable channels in tests, and the current GUI can open/prepare/play user files.","Dated mono-monitor human evidence."
wave-relay-basic-release-gate-audit-v1,4,"32-channel WAV plays 1:1 to a 32+ Core Audio device",partial,Render-proven,"32-channel 1:1 routing is covered in memory.","32+ output device capture or physical route evidence."
wave-relay-basic-release-gate-audit-v1,5,"Source wider than 32 channels ignores above-32 in 1:1 and warns",pass,Unit-proven,"Source validation and playback engine tests cover above-32 behavior and warnings.","UI smoke before user-facing claim."
wave-relay-basic-release-gate-audit-v1,6,"Source wider than 32 channels contributes all readable channels to mono downmix when safe",pass,Headless-buffer-proven,"Mono headless acceptance covers above-32 contribution.","Human monitor evidence before local-ready claim."
wave-relay-basic-release-gate-audit-v1,7,"32-file multi-mono folder plays 1:1 to a 32+ channel device",partial,"Fixture/runtime-preparation-proven","Multi-mono validation, preparation, runtime handoff, and partial 1:1 playback are modeled and tested.","32+ virtual capture or physical route evidence."
wave-relay-basic-release-gate-audit-v1,8,"Mixed bit-depth multi-mono folders are rejected",pass,Fixture-proven,"Source validation and fixture verification reject unsupported mixed sets.","None for validation claim."
wave-relay-basic-release-gate-audit-v1,9,"Mismatched sample counts are rejected for 1:1",pass,Fixture-proven,"Source validation and fixture verification reject mismatched sample counts.","None for validation claim."
wave-relay-basic-release-gate-audit-v1,10,"32-channel meter is always visible",pass,"Unit-proven + Human-smoke-observed","Meter handoff/model/UI text path exists, tests cover visibility model, and the U9 smoke observed the program meter.","None for UI visibility claim."
wave-relay-basic-release-gate-audit-v1,11,"Mono downmix meter is always visible",pass,"Unit-proven + Human-smoke-observed","Meter handoff/model/UI text path exists, tests cover visibility model, and the U9 smoke observed the mono meter text.","None for UI visibility claim."
wave-relay-basic-release-gate-audit-v1,12,"Any Core Audio output device can be selected",partial,"UI/model-proven","Device selection UI and non-callback device-change policy exist.","Human device-switch pass for final release claim."
wave-relay-basic-release-gate-audit-v1,13,"Output channel count is visible",pass,"Device-visible + Human-smoke-observed","Device status model and current app UI show visible and active output counts; U9 smoke observed current output facts.","None for visibility claim."
wave-relay-basic-release-gate-audit-v1,14,"Insufficient output channels block 1:1",pass,Headless-buffer-proven,"Playback engine tests cover insufficient active output capacity and silence publication.","None for headless claim."
wave-relay-basic-release-gate-audit-v1,15,"Volume works with smoothing",pass,Render-proven,"JUCE SmoothedValue master gain tests cover ramped output.","Human UI smoke for slider behavior."
wave-relay-basic-release-gate-audit-v1,16,"Bit-perfect status is accurate",pass,Unit-proven,"Playback status model tests cover unity 1:1, mono, SRC, and non-unity volume states.","Runtime playback proof before user release claim."
wave-relay-basic-release-gate-audit-v1,17,"Sample-rate mismatch does not block playback solely due to mismatch",partial,Unit-proven,"Status model separates mismatch from hard validation failure.","Approved runtime SRC/playback path before audible claim."
wave-relay-basic-release-gate-audit-v1,18,"SRC/not-bit-perfect status is visible when rates differ",pass,Unit-proven,"Playback status model tests cover SRC ON and SRC unavailable states.","Human UI smoke for final release claim."
wave-relay-basic-release-gate-audit-v1,19,"Mismatched-rate playback does not run at wrong speed or pitch",blocked,Policy-proven,"Runtime user-file preparation exists, but SRC-unavailable policy blocks mismatched-rate playback instead of allowing wrong-speed output.","Approved SRC path and output comparison evidence before audible mismatch playback."
wave-relay-basic-release-gate-audit-v1,20,"No dedicated custom SRC is required in basic release",pass,Audit-proven,"No custom SRC dependency or implementation exists.","Reaudit if playback/SRC is added."
wave-relay-basic-release-gate-audit-v1,21,"Sidecar metadata displays read-only",pass,"Unit-proven + Human-smoke-observed","Metadata sidecar parser and summary tests cover display-only behavior; U9 smoke observed JSON metadata in the GUI.","None for display-only claim."
wave-relay-basic-release-gate-audit-v1,22,"Album art placeholder displays",pass,"Unit-proven + Human-smoke-observed","Metadata sidecar tests cover missing art placeholder behavior; U9 smoke observed the placeholder.","None for placeholder claim."
wave-relay-basic-release-gate-audit-v1,23,"Expanded metadata tray displays full sidecar details",partial,"UI/model-proven","Diagnostics tab has metadata detail and tests cover sidecar fields.","Human diagnostics-tab pass for final release claim."
wave-relay-basic-release-gate-audit-v1,24,"Callback passes guardrails",pass,Audit-proven,"Realtime guardrail passes through hardening bundle and direct scanner.","Repeat before any release label."
wave-relay-basic-release-gate-audit-v1,25,"UI stays responsive during load/playback",partial,"Human-smoke-observed","U9 smoke recorded successful source open/playback workflow without crash.","Longer soak or automated UI responsiveness timing before stronger release claim."
wave-relay-basic-release-gate-audit-v1,26,"Unsupported sources fail clearly and do not crash",pass,"Fixture-proven + Workflow-proven","Source validation, invalid fixture tests, and PlaybackWorkflowStateMachineTest cover clear failures and rejected Play/seek from InvalidSource.","Human invalid-source GUI pass before final release claim."
CSV_EOF

printf 'Basic release gate audit report: %s\n' "$REPORT"
printf 'Basic release gate audit CSV: %s\n' "$SUMMARY"
