#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-$ROOT/docs/testing/release-candidate-artifacts}"
PRODUCTION_OUT="$OUT_DIR/production-preflight"
REPORT="$OUT_DIR/release-candidate-hardening-report.md"
SUMMARY="$OUT_DIR/release-candidate-summary.csv"
TIMESTAMP="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"

mkdir -p "$OUT_DIR"

printf 'Running production preflight for release-candidate hardening...\n'
"$ROOT/scripts/run_production_preflight.sh" "$PRODUCTION_OUT"

cat > "$REPORT" <<REPORT_EOF
# Wave Relay Release Candidate Hardening Report

Generated: $TIMESTAMP

## Automated Evidence

- Production preflight: pass. See \`$PRODUCTION_OUT/production-preflight-report.md\`.
- Local qualification: pass through production preflight.
- Full test suite: pass through local qualification.
- Fixture verification: pass through local qualification.
- Realtime guardrail: pass through local qualification.
- Debug build: pass through production preflight.
- Release build: pass through production preflight.
- Callback timing summary: pass through \`PlaybackEngineHardeningTest\` in the full test suite.
- Callback allocation/blocking evidence: pass through realtime guardrail plus callback-adjacent source scan.
- Invalid input sweep: pass through \`SourceValidationTest\`, \`MetadataSidecarTest\`, and generated fixture verification.

## Manual/External Evidence Status

- UI smoke: not claimed by this automated hardening run.
- Local monitor human test: not claimed by this automated hardening run.
- BlackHole virtual-device capture: not claimed by this automated hardening run.
- Device disconnect/reconnect: not claimed by this automated hardening run.
- Long-duration local app soak: not claimed because user-file playback and runtime transport are not enabled yet.
- DVS/Dante manual gate: not claimed.
- Sonic Sphere physical speaker proof: not claimed.

## Release Label

- Candidate label from automated evidence: \`Headless-buffer-proven\`.
- Public release label: not assigned.

The current app has no UI file loader, user-file playback, output-mode switch, device-selection UI, or transport UI. Do not label this build \`Local-ready\`, \`Multichannel-ready\`, \`Dante-ready\`, or \`Speaker-proven\` unless matching external evidence is attached.

## Known Limitations

- Visible app remains a diagnostic shell with no user-source playback workflow.
- Local monitor proof requires a human test after user-source playback or an explicit runtime test mode exists.
- Multichannel local readiness requires BlackHole 32/64 or equivalent capture evidence.
- Dante readiness requires DVS/Dante Controller route export and clock evidence.
- Speaker proof requires physical speaker or trusted on-site capture identity proof plus soak.
REPORT_EOF

cat > "$SUMMARY" <<CSV_EOF
schema_version,generated_utc,production_preflight,local_qualification,full_suite,fixture_verify,realtime_guardrail,debug_build,release_build,callback_timing,invalid_input_sweep,public_release_label
wave-relay-release-candidate-hardening-v1,$TIMESTAMP,pass,pass,pass,pass,pass,pass,pass,pass,pass,not-assigned
CSV_EOF

printf 'Release candidate hardening report: %s\n' "$REPORT"
printf 'Release candidate summary CSV: %s\n' "$SUMMARY"
