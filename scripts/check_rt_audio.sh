#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

SHARED_INDEX="/Users/jeremyguillory/Documents/vibecode-projects/All-projects-assets/research reports/realtime-audio-code-library-index.md"
failures=0

fail() {
  printf 'ERROR: %s\n' "$1" >&2
  failures=$((failures + 1))
}

require_file() {
  local path="$1"
  if [[ ! -f "$path" ]]; then
    fail "Missing required file: $path"
  fi
}

require_file "AGENTS.md"
require_file "docs/rt/audio_surface_registry.md"
require_file "docs/rt/realtime-audio-code-library-index.md"
require_file "docs/rt/realtime_contract.md"
require_file "docs/rt/codex_workflow.md"
require_file "docs/rt/thread_map.md"
require_file "docs/rt/playback_state_graph.md"
require_file "docs/rt/playback_state_graph_contract.yaml"
require_file "docs/rt/adr/0019-playback-state-graph-contract.md"
require_file "docs/rt/adr/README.md"
require_file "docs/rt/adr/template.md"
require_file "scripts/check_playback_state_graph_contract.py"

if ! python3 "scripts/check_playback_state_graph_contract.py"; then
  fail "Playback state graph contract check failed."
fi

if [[ -f "docs/rt/realtime-audio-code-library-index.md" ]]; then
  if ! grep -Fq "$SHARED_INDEX" "docs/rt/realtime-audio-code-library-index.md"; then
    fail "Project-local realtime index does not name the shared index path."
  fi
fi

if [[ ! -r "$SHARED_INDEX" ]]; then
  fail "Shared realtime library index is unreadable: $SHARED_INDEX"
else
  for marker in "Decision: use" "Decision: study" "Decision: manual-review" "Decision: avoid"; do
    if ! grep -Fq "$marker" "$SHARED_INDEX"; then
      fail "Shared realtime library index is missing marker: $marker"
    fi
  done
fi

if [[ -f "AGENTS.md" ]]; then
  begin_count="$(grep -Fc '<!-- BEGIN: RT_AUDIO_REUSE_AND_REGISTRY_POLICY -->' AGENTS.md || true)"
  end_count="$(grep -Fc '<!-- END: RT_AUDIO_REUSE_AND_REGISTRY_POLICY -->' AGENTS.md || true)"
  if [[ "$begin_count" != "1" || "$end_count" != "1" ]]; then
    fail "AGENTS.md must contain exactly one realtime policy block."
  fi
fi

if [[ -f "docs/rt/audio_surface_registry.md" ]]; then
  if ! grep -Eq '^## AUD-[0-9]{3}:' "docs/rt/audio_surface_registry.md"; then
    fail "Audio surface registry has no AUD-XXX entries."
  fi
fi

source_dirs=()
while IFS= read -r dir; do
  source_dirs+=("$dir")
done < <(find . -type d -name Source -print)

scan_files=()
while IFS= read -r file; do
  scan_files+=("$file")
done < <(find . -path './Source/rt/*' -type f \( -name '*.h' -o -name '*.hpp' -o -name '*.hh' -o -name '*.c' -o -name '*.cc' -o -name '*.cpp' -o -name '*.m' -o -name '*.mm' \) -print)

while IFS= read -r file; do
  scan_files+=("$file")
done < <(find . -path './Source/*' -type f \( -name '*.h' -o -name '*.hpp' -o -name '*.hh' -o -name '*.c' -o -name '*.cc' -o -name '*.cpp' -o -name '*.m' -o -name '*.mm' \) -print0 | xargs -0 grep -El 'prepareToPlay|getNextAudioBlock|releaseResources|processBlock|audioDeviceIOCallback|AudioIODeviceCallback' 2>/dev/null || true)

if [[ "${#scan_files[@]}" -gt 0 ]]; then
  unique_scan_list="$(mktemp /tmp/wave-relay-rt-scan.XXXXXX)"
  printf '%s\n' "${scan_files[@]}" | sort -u > "$unique_scan_list"

  banned_regex='std::mutex|std::lock_guard|std::unique_lock|std::condition_variable|malloc[[:space:]]*\(|free[[:space:]]*\(|(^|[^[:alnum:]_])new([^[:alnum:]_]|$)|(^|[^[:alnum:]_])delete([^[:alnum:]_]|$)|std::cout|printf[[:space:]]*\(|DBG[[:space:]]*\(|Logger|FileChooser|juce::File|MessageManager|callAsync|std::async|std::future|(^|[^[:alnum:]_])sleep([^[:alnum:]_]|$)|(^|[^[:alnum:]_])wait([^[:alnum:]_]|$)|JSON|Xml'

  while IFS= read -r file; do
    if grep -En "$banned_regex" "$file"; then
      fail "Banned callback-adjacent pattern found in $file"
    fi
  done < "$unique_scan_list"

  rm -f "$unique_scan_list"
fi

printf 'Source directories found: %s\n' "${#source_dirs[@]}"

if [[ "$failures" -ne 0 ]]; then
  printf 'Realtime guardrail failed with %s issue(s).\n' "$failures" >&2
  exit 1
fi

printf 'Realtime guardrail passed.\n'
