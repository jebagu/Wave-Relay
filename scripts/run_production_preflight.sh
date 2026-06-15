#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-$ROOT/docs/testing/production-gate-artifacts}"
LOCAL_OUT="$OUT_DIR/local-qualification"
REPORT="$OUT_DIR/production-preflight-report.md"
SUMMARY="$OUT_DIR/production-preflight-summary.csv"
TEMPLATE="$OUT_DIR/production-result-template.md"
DEVICE_SNAPSHOT="$OUT_DIR/coreaudio-production-device-snapshot.txt"
TIMESTAMP="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"

mkdir -p "$OUT_DIR"

device_note="Core Audio production device snapshot unavailable: system_profiler command not found."
dvs_note="DVS unavailable: no Core Audio device name containing Dante Virtual Soundcard or DVS was found."

if command -v system_profiler >/dev/null 2>&1; then
  if system_profiler SPAudioDataType > "$DEVICE_SNAPSHOT" 2>&1; then
    device_note="Core Audio production device snapshot captured at $DEVICE_SNAPSHOT."

    if grep -Eiq 'Dante Virtual Soundcard|(^|[^[:alpha:]])DVS([^[:alpha:]]|$)' "$DEVICE_SNAPSHOT"; then
      dvs_note="DVS visible in the Core Audio snapshot. This is device visibility only; Dante Controller route export and physical/capture proof are still required."
    fi
  else
    device_note="Core Audio production device snapshot failed; see $DEVICE_SNAPSHOT."
  fi
else
  printf '%s\n' "$device_note" > "$DEVICE_SNAPSHOT"
fi

printf 'Running local qualification preflight...\n'
"$ROOT/scripts/run_local_qualification.sh" "$LOCAL_OUT"

printf 'Running Debug build...\n'
"$ROOT/scripts/build_debug_macos.sh"

printf 'Running Release build...\n'
"$ROOT/scripts/build_release_macos.sh"

cat > "$REPORT" <<REPORT_EOF
# Wave Relay Dante/Sonic Sphere Production Preflight

Generated: $TIMESTAMP

## Automated Preflight

- Local qualification: pass. See \`$LOCAL_OUT/local-multichannel-qualification-report.md\`.
- Debug build: pass.
- Release build: pass.
- Realtime guardrail: pass through local qualification.
- Fixture verification: pass through local qualification.
- $device_note
- $dvs_note

## Manual Evidence Still Required

- Wired gigabit Dante network confirmation.
- DVS or Dante/Core Audio device selected and configured for at least 32 outputs.
- Dante Controller sample-rate and clock-domain confirmation.
- Dante Controller route/subscription export for channels 1 through 32.
- Wave Relay device output-count confirmation.
- 32-channel channel walk through the intended route.
- Per-channel identity confirmation by physical speaker observation or trusted capture.
- 30-minute soak at intended production buffer size.

## Claims From This Preflight

- Dante-ready: not claimed.
- Speaker-proven: not claimed.
- Dante-routed: not claimed.
- Physical Sonic Sphere proof: not claimed.

This preflight is not a substitute for Dante Controller route export, channel identity proof, or physical/capture evidence.
REPORT_EOF

cat > "$TEMPLATE" <<'TEMPLATE_EOF'
# Wave Relay Production Result Template

## Session

- Date/time:
- Operator:
- Wave Relay build:
- Git revision:
- Output device:
- Device sample rate:
- Device buffer size:
- DVS/Dante device channel count:
- Sonic Sphere / receiver target:

## Automated Preflight

- Production preflight report path:
- Local qualification report path:
- Debug build result:
- Release build result:
- Realtime guardrail result:
- Fixture verification result:
- Device snapshot path:

## Dante Network

- Wired gigabit network confirmed: yes/no
- Wi-Fi in Dante path: yes/no
- DVS running before Wave Relay launch: yes/no
- Dante Controller route export path:
- DVS sample rate:
- Receiver sample rate:
- Clock master:
- Clock-domain status:
- Pull-up/down status:

## Route Map

| Source Channel | Intended Target | Dante Subscription | Identity Verified | Evidence |
| --- | --- | --- | --- | --- |
| CH001 | Speaker 01 |  |  |  |
| CH002 | Speaker 02 |  |  |  |
| CH003 | Speaker 03 |  |  |  |
| CH004 | Speaker 04 |  |  |  |
| CH005 | Speaker 05 |  |  |  |
| CH006 | Speaker 06 |  |  |  |
| CH007 | Speaker 07 |  |  |  |
| CH008 | Speaker 08 |  |  |  |
| CH009 | Speaker 09 |  |  |  |
| CH010 | Speaker 10 |  |  |  |
| CH011 | Speaker 11 |  |  |  |
| CH012 | Speaker 12 |  |  |  |
| CH013 | Speaker 13 |  |  |  |
| CH014 | Speaker 14 |  |  |  |
| CH015 | Speaker 15 |  |  |  |
| CH016 | Speaker 16 |  |  |  |
| CH017 | Speaker 17 |  |  |  |
| CH018 | Speaker 18 |  |  |  |
| CH019 | Speaker 19 |  |  |  |
| CH020 | Speaker 20 |  |  |  |
| CH021 | Speaker 21 |  |  |  |
| CH022 | Speaker 22 |  |  |  |
| CH023 | Speaker 23 |  |  |  |
| CH024 | Speaker 24 |  |  |  |
| CH025 | Speaker 25 |  |  |  |
| CH026 | Speaker 26 |  |  |  |
| CH027 | Speaker 27 |  |  |  |
| CH028 | Speaker 28 |  |  |  |
| CH029 | Speaker 29 |  |  |  |
| CH030 | Speaker 30 |  |  |  |
| CH031 | LFE 1 |  |  |  |
| CH032 | LFE 2 |  |  |  |

## Channel Walk

- Channel-walk source:
- Start time:
- End time:
- All 32 identities verified: yes/no
- Missing or swapped channels:
- Inactive channels silent: yes/no
- Evidence path:

## Soak

- Duration:
- Production buffer size:
- Dropouts observed:
- Clock warnings:
- Route/subscription warnings:
- Unexpected mutes:
- Memory trend:
- Result:

## Final Label

Choose exactly one label and attach matching evidence:

- Local-ready:
- Multichannel-ready:
- Dante-ready:
- Speaker-proven:

## Stop Conditions

Mark any stop condition that occurred:

- Wi-Fi in Dante path:
- DVS not running before app launch:
- DVS/receiver sample-rate mismatch:
- Clock-domain warning:
- Missing Dante subscription:
- Channel identity mismatch:
- Physical/capture proof missing:
- Soak failed:
- App build/test/guardrail failed:
TEMPLATE_EOF

cat > "$SUMMARY" <<CSV_EOF
schema_version,generated_utc,local_qualification,debug_build,release_build,realtime_guardrail,fixture_verify,dvs_visibility,dante_ready,speaker_proven
wave-relay-production-preflight-v1,$TIMESTAMP,pass,pass,pass,pass,pass,unverified,not-claimed,not-claimed
CSV_EOF

printf 'Production preflight report: %s\n' "$REPORT"
printf 'Production result template: %s\n' "$TEMPLATE"
printf 'Production preflight CSV: %s\n' "$SUMMARY"
