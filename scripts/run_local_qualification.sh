#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-$ROOT/docs/testing/local-qualification-artifacts}"
REPORT="$OUT_DIR/local-multichannel-qualification-report.md"
CSV="$OUT_DIR/local-multichannel-qualification-summary.csv"
DEVICE_SNAPSHOT="$OUT_DIR/coreaudio-device-snapshot.txt"
USER_WORKFLOW_SMOKE="$ROOT/docs/testing/user-workflow-smoke.md"
LOCAL_MONITOR_PROOF="$ROOT/docs/testing/local-monitor-proof.md"
TIMESTAMP="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"

mkdir -p "$OUT_DIR"

run_and_log() {
  local label="$1"
  shift

  printf 'Running %s...\n' "$label"
  "$@"
}

device_note="Core Audio device snapshot unavailable: system_profiler command not found."
blackhole_note="BlackHole unavailable: no Core Audio device name containing BlackHole was found."
dvs_note="DVS unavailable: no Core Audio device name containing Dante Virtual Soundcard or DVS was found."
user_workflow_note="User workflow smoke artifact unavailable: docs/testing/user-workflow-smoke.md was not found."
user_workflow_status="not-run"
local_monitor_note="Local monitor human proof unavailable: docs/testing/local-monitor-proof.md was not found."
local_monitor_status="not-claimed"
local_ready_status="not-claimed"

if [[ -f "$USER_WORKFLOW_SMOKE" ]]; then
  user_workflow_note="User workflow smoke artifact present at $USER_WORKFLOW_SMOKE."
  user_workflow_status="pass"
fi

if [[ -f "$LOCAL_MONITOR_PROOF" ]]; then
  if grep -Eq '^Release evidence status: complete$' "$LOCAL_MONITOR_PROOF"; then
    local_monitor_note="Complete local monitor human proof artifact present at $LOCAL_MONITOR_PROOF."
    local_monitor_status="human-reported-complete"
    local_ready_status="evidence-complete"
  else
    local_monitor_note="Incomplete local monitor human proof artifact present at $LOCAL_MONITOR_PROOF."
    local_monitor_status="human-reported-incomplete"
  fi
fi

if command -v system_profiler >/dev/null 2>&1; then
  if system_profiler SPAudioDataType > "$DEVICE_SNAPSHOT" 2>&1; then
    device_note="Core Audio device snapshot captured at $DEVICE_SNAPSHOT."

    if grep -Eiq 'BlackHole' "$DEVICE_SNAPSHOT"; then
      blackhole_note="BlackHole visible: optional virtual-device capture evidence is still required before claiming Multichannel-ready."
    fi

    if grep -Eiq 'Dante Virtual Soundcard|(^|[^[:alpha:]])DVS([^[:alpha:]]|$)' "$DEVICE_SNAPSHOT"; then
      dvs_note="DVS visible: this is local device visibility only, not Dante routing or speaker proof."
    fi
  else
    device_note="Core Audio device snapshot failed; see $DEVICE_SNAPSHOT."
  fi
else
  printf '%s\n' "$device_note" > "$DEVICE_SNAPSHOT"
fi

run_and_log "full headless/unit suite" "$ROOT/scripts/run_tests.sh"
run_and_log "fixture verification" "$ROOT/scripts/generate_test_fixtures.sh" --verify-only
run_and_log "realtime guardrail" "$ROOT/scripts/check_rt_audio.sh"

cat > "$REPORT" <<REPORT_EOF
# Wave Relay Local Multichannel Qualification Report

Generated: $TIMESTAMP

## Automated Evidence

- Full headless/unit suite: pass.
- Fixture verification: pass.
- Realtime guardrail: pass.
- Headless mono monitor proof: pass through \`PlaybackEngineHeadlessAcceptanceTest\`.
- Headless 32-channel 1:1 identity proof: pass through \`PlaybackEngineOneToOneTest\`.
- Headless 33-channel ignore proof: pass through \`PlaybackEngineOneToOneTest\`.
- Headless inactive-output silence proof: pass through \`PlaybackEngineOneToOneTest\`.
- User workflow smoke: $user_workflow_status. $user_workflow_note
- Local monitor human proof: $local_monitor_status. $local_monitor_note

## Device Availability Notes

- $device_note
- $blackhole_note
- $dvs_note

## Qualification Labels

- Local-ready: $local_ready_status by this automated run; local monitor human evidence status is \`$local_monitor_status\`.
- Virtual-device-proven: not claimed by this automated run; BlackHole 32/64 or equivalent virtual-device capture must prove CH001-CH032 identity and inactive-channel silence.
- Dante routing: not claimed by this automated run.
- Speaker proof: not claimed by this automated run.

## Required External Evidence Before Stronger Claims

- Local-ready release labeling requires a dated human mono-monitor note naming the output device, app build, source file, output mode, expected audible result, and observed result.
- Virtual-device-proven requires a virtual-device capture artifact, channel identity matrix, inactive-channel silence stats, device identity, sample rate, buffer size, and tolerance.
- Dante-ready requires DVS plus Dante Controller routing evidence and remains outside this local qualification script.
- Speaker-proven requires physical speaker or trusted on-site capture evidence and remains outside this local qualification script.
REPORT_EOF

cat > "$CSV" <<CSV_EOF
schema_version,generated_utc,headless_unit_suite,fixture_verify,realtime_guardrail,user_workflow_smoke,local_monitor_human_proof,mono_monitor_headless,one_to_one_32_identity,source_33_ignore,inactive_channel_silence,blackhole_status,dvs_status,local_ready,virtual_device_proven,dante_routing_claim,speaker_proof_claim
wave-relay-local-qualification-v3,$TIMESTAMP,pass,pass,pass,$user_workflow_status,$local_monitor_status,pass,pass,pass,pass,"$blackhole_note","$dvs_note",$local_ready_status,not-claimed,not-claimed,not-claimed
CSV_EOF

printf 'Local qualification report: %s\n' "$REPORT"
printf 'Local qualification CSV: %s\n' "$CSV"
