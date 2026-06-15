#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-$ROOT/docs/testing/local-qualification-artifacts}"
REPORT="$OUT_DIR/local-multichannel-qualification-report.md"
CSV="$OUT_DIR/local-multichannel-qualification-summary.csv"
DEVICE_SNAPSHOT="$OUT_DIR/coreaudio-device-snapshot.txt"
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

## Device Availability Notes

- $device_note
- $blackhole_note
- $dvs_note

## Qualification Labels

- Local-ready: not claimed by this automated run; a built-in or headphone mono-monitor human test must be attached.
- Multichannel-ready: not claimed by this automated run; BlackHole 32/64 or equivalent virtual-device capture must prove CH001-CH032 identity and inactive-channel silence.
- Dante routing: not claimed by this automated run.
- Speaker proof: not claimed by this automated run.

## Required External Evidence Before Stronger Claims

- Local-ready requires a dated human mono-monitor note naming the output device and expected audible result.
- Multichannel-ready requires a virtual-device capture artifact, channel identity matrix, inactive-channel silence stats, device identity, sample rate, buffer size, and tolerance.
- Dante-ready requires DVS plus Dante Controller routing evidence and remains outside this local qualification script.
- Speaker-proven requires physical speaker or trusted on-site capture evidence and remains outside this local qualification script.
REPORT_EOF

cat > "$CSV" <<CSV_EOF
schema_version,generated_utc,headless_unit_suite,fixture_verify,realtime_guardrail,mono_monitor_headless,one_to_one_32_identity,source_33_ignore,inactive_channel_silence,blackhole_status,dvs_status,local_ready,multichannel_ready,dante_routing_claim,speaker_proof_claim
wave-relay-local-qualification-v1,$TIMESTAMP,pass,pass,pass,pass,pass,pass,pass,"$blackhole_note","$dvs_note",not-claimed,not-claimed,not-claimed,not-claimed
CSV_EOF

printf 'Local qualification report: %s\n' "$REPORT"
printf 'Local qualification CSV: %s\n' "$CSV"
