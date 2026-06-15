#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/docs/testing/local-monitor-proof.md"
SOURCE_FILE="human-test-files/01-single-wav/no-sidecar/mono_tone_1k_48k_16bit.wav"
OUTPUT_MODE="Mono downmix"
EXPECTED_RESULT="audible mono local monitor output, no crash, and no proof-label overclaim"
OBSERVED_RESULT=""
OUTPUT_DEVICE=""
APP_BUILD=""
APP_CONFIGURATION=""
EVIDENCE_STATUS="complete"

usage() {
  cat <<USAGE
Usage:
  scripts/record_local_monitor_proof.sh \\
    --output-device "Studio Display Speakers" \\
    --app-build "debug-20260615191943" \\
    --observed-result "Audible mono output; app remained responsive; labels stayed conservative."

Optional:
  --source-file PATH
  --output-mode TEXT
  --expected-result TEXT
  --app-configuration TEXT
  --out PATH
  --incomplete

This records local mono-monitor human evidence only. It never claims virtual,
Dante, Sonic Sphere, or speaker proof.
USAGE
}

read_build_info() {
  local header="$ROOT/Builds/MacOSX/build/generated/WaveRelayGeneratedBuildInfo.h"
  if [[ -f "$header" ]]; then
    if [[ -z "$APP_BUILD" ]]; then
      APP_BUILD="$(sed -n 's/^#define WAVE_RELAY_BUILD_NUMBER "\(.*\)"/\1/p' "$header" | head -n 1)"
    fi
    if [[ -z "$APP_CONFIGURATION" ]]; then
      APP_CONFIGURATION="$(sed -n 's/^#define WAVE_RELAY_BUILD_CONFIGURATION "\(.*\)"/\1/p' "$header" | head -n 1)"
    fi
  fi
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --output-device)
      OUTPUT_DEVICE="${2:-}"
      shift 2
      ;;
    --app-build)
      APP_BUILD="${2:-}"
      shift 2
      ;;
    --app-configuration)
      APP_CONFIGURATION="${2:-}"
      shift 2
      ;;
    --source-file)
      SOURCE_FILE="${2:-}"
      shift 2
      ;;
    --output-mode)
      OUTPUT_MODE="${2:-}"
      shift 2
      ;;
    --expected-result)
      EXPECTED_RESULT="${2:-}"
      shift 2
      ;;
    --observed-result)
      OBSERVED_RESULT="${2:-}"
      shift 2
      ;;
    --out)
      OUT="${2:-}"
      shift 2
      ;;
    --incomplete)
      EVIDENCE_STATUS="incomplete"
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      printf 'Unknown argument: %s\n\n' "$1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

read_build_info

missing=()
[[ -n "$OUTPUT_DEVICE" ]] || missing+=("--output-device")
[[ -n "$APP_BUILD" ]] || missing+=("--app-build")
[[ -n "$SOURCE_FILE" ]] || missing+=("--source-file")
[[ -n "$OUTPUT_MODE" ]] || missing+=("--output-mode")
[[ -n "$EXPECTED_RESULT" ]] || missing+=("--expected-result")
[[ -n "$OBSERVED_RESULT" ]] || missing+=("--observed-result")

if [[ ${#missing[@]} -gt 0 && "$EVIDENCE_STATUS" == "complete" ]]; then
  printf 'Missing required complete-proof fields: %s\n\n' "${missing[*]}" >&2
  usage >&2
  exit 2
fi

if [[ ${#missing[@]} -gt 0 ]]; then
  EVIDENCE_STATUS="incomplete"
fi

mkdir -p "$(dirname "$OUT")"

timestamp="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"
git_revision="$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || printf 'unknown')"

cat > "$OUT" <<EOF
# Local Monitor Human Proof

Date: $timestamp
Release evidence status: $EVIDENCE_STATUS

## Scope

This note records local mono-monitor human evidence. It covers only the local mono monitor workflow. It does not prove virtual-device capture, Dante routing, Sonic Sphere routing, or physical speaker identity.

## Evidence

- Output device: ${OUTPUT_DEVICE:-not recorded}
- App build: ${APP_BUILD:-not recorded}
- App configuration: ${APP_CONFIGURATION:-not recorded}
- Source file: ${SOURCE_FILE:-not recorded}
- Output mode: ${OUTPUT_MODE:-not recorded}
- Expected result: ${EXPECTED_RESULT:-not recorded}
- Observed result: ${OBSERVED_RESULT:-not recorded}
- Git revision at evidence recording: $git_revision

## Limits

- Virtual capture file or channel identity matrix: not attached.
- Dante Controller route export, DVS clock evidence, Sonic Sphere routing proof, physical speaker proof, or soak evidence: not attached.

## Proof Lane Impact

- \`Local-monitor-human-reported\`: present when the observed result records a human pass.
- \`Local-ready\`: ${EVIDENCE_STATUS}; public release labeling still requires this artifact to remain complete and matching generated qualification output.
- \`Virtual-device-proven\`: not claimed.
- \`Dante-ready\`: not claimed.
- \`Speaker-proven\`: not claimed.
EOF

printf 'Local monitor proof written: %s\n' "$OUT"
