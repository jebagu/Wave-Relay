#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

targets=()
while IFS= read -r target; do
  targets+=("$target")
done < <(find . \( -path '*/Builds/MacOSX/*.xcworkspace' -o -path '*/Builds/MacOSX/*.xcodeproj' \) -print | sort)

if [[ "${#targets[@]}" -eq 0 ]]; then
  echo "ERROR: No Xcode workspace or project found under */Builds/MacOSX/*." >&2
  echo "Generate or import the JUCE project before running the Debug macOS build." >&2
  exit 1
fi

if [[ "${#targets[@]}" -ne 1 ]]; then
  echo "ERROR: Expected exactly one Xcode workspace or project under */Builds/MacOSX/*, found ${#targets[@]}:" >&2
  printf '  %s\n' "${targets[@]}" >&2
  exit 1
fi

target="${targets[0]}"
project_name="$(basename "$ROOT" | tr -cd '[:alnum:]_-')"
derived_data="${DERIVED_DATA:-/private/tmp/codex-${project_name}-DerivedData}"

if [[ "$target" == *.xcworkspace ]]; then
  container_flag="-workspace"
else
  container_flag="-project"
fi

list_json="$(mktemp /tmp/wave-relay-xcodebuild-list.XXXXXX.json)"
xcodebuild -list -json "$container_flag" "$target" > "$list_json"

schemes_text="$(python3 - "$list_json" <<'PY'
import json
import sys

with open(sys.argv[1], "r", encoding="utf-8") as handle:
    data = json.load(handle)

container = data.get("workspace") or data.get("project") or {}
for scheme in container.get("schemes", []):
    print(scheme)
PY
)"

rm -f "$list_json"

schemes=()
while IFS= read -r scheme; do
  [[ -n "$scheme" ]] && schemes+=("$scheme")
done <<< "$schemes_text"

if [[ -n "${SCHEME:-}" ]]; then
  scheme="$SCHEME"
elif [[ "${#schemes[@]}" -eq 1 ]]; then
  scheme="${schemes[0]}"
else
  echo "ERROR: Expected exactly one scheme, found ${#schemes[@]}. Set SCHEME=\"<scheme>\" and rerun." >&2
  printf '  %s\n' "${schemes[@]}" >&2
  exit 1
fi

cmd=(
  xcodebuild
  "$container_flag" "$target"
  -scheme "$scheme"
  -configuration Debug
  -derivedDataPath "$derived_data"
  build
)

printf 'Running:'
printf ' %q' "${cmd[@]}"
printf '\n'

"${cmd[@]}"
