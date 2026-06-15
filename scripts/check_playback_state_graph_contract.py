#!/usr/bin/env python3
"""Validate the playback state graph docs and compact YAML contract."""

from __future__ import annotations

import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
GRAPH = ROOT / "docs/rt/playback_state_graph.md"
LEGACY_GRAPH = ROOT / "docs/rt/playback_state_machine_graph.md"
CONTRACT = ROOT / "docs/rt/playback_state_graph_contract.yaml"
ADR = ROOT / "docs/rt/adr/0019-playback-state-graph-contract.md"
REGISTRY = ROOT / "docs/rt/audio_surface_registry.md"
WORKFLOW = ROOT / "docs/rt/codex_workflow.md"
AGENTS = ROOT / "AGENTS.md"

REQUIRED_KEYS = {
    "stable_states",
    "transient_states",
    "events",
    "guards",
    "allowed_transitions",
    "rejected_transitions",
    "required_context_fields",
}

REQUIRED_REJECTIONS = {
    ("NoSource", "PLAY"),
    ("InvalidSource", "PLAY"),
    ("NoSource", "SEEK_*"),
    ("InvalidSource", "SEEK_*"),
    ("Any", "SEEK_COMMITTED"),
    ("Playing", "REPLACE_SOURCE_REQUESTED"),
    ("Any", "BIT_PERFECT_TRUE"),
    ("AudioCallback", "PARSE_PLAYLIST"),
    ("AudioCallback", "PARSE_M3U"),
    ("AudioCallback", "FILE_IO"),
}

REQUIRED_CONTEXT_FIELDS = {
    "sourceKind",
    "activeRequestId",
    "sourcePrepared",
    "preparedSourceShape",
    "sourceChannels",
    "routedChannels",
    "sourceLengthSamples",
    "positionSamples",
    "playlistItems",
    "transportState",
    "lastStableTransportState",
    "returnStateAfterTransient",
    "playIntent",
    "seekTargetSamples",
    "outputMode",
    "activeOutputChannels",
    "hasOutputDevice",
    "deviceSampleRate",
    "srcApproved",
    "srcActive",
    "srcRequired",
    "sampleRatePolicyAllows",
    "volumeLinear",
    "volumeIsUnity",
    "warnings",
    "blockedReason",
    "bitPerfectStatus",
    "bitPerfectReasons",
    "proofLane",
    "proofLabels",
    "reportLabels",
}


def fail(message: str) -> None:
    print(f"ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)


def require_file(path: Path) -> str:
    if not path.is_file():
        fail(f"Missing required file: {path.relative_to(ROOT)}")
    return path.read_text(encoding="utf-8")


def parse_simple_yaml_lists(text: str) -> dict[str, list[str]]:
    result: dict[str, list[str]] = {}
    current_key: str | None = None

    for line_number, raw_line in enumerate(text.splitlines(), start=1):
        line_without_comment = raw_line.split("#", 1)[0].rstrip()
        if not line_without_comment.strip():
            continue

        key_match = re.match(r"^([A-Za-z_][A-Za-z0-9_]*):\s*$", line_without_comment)
        if key_match:
            current_key = key_match.group(1)
            result[current_key] = []
            continue

        item_match = re.match(r"^\s+-\s+(.*?)\s*$", line_without_comment)
        if item_match and current_key is not None:
            item = item_match.group(1).strip()
            if (item.startswith('"') and item.endswith('"')) or (item.startswith("'") and item.endswith("'")):
                item = item[1:-1]
            result[current_key].append(item)
            continue

        fail(f"Unsupported YAML contract syntax at line {line_number}: {raw_line}")

    return result


def states_from_markdown(graph_text: str) -> set[str]:
    states: set[str] = set()

    mermaid_match = re.search(r"```mermaid\n(?P<body>.*?)```", graph_text, flags=re.S)
    if mermaid_match:
        for line in mermaid_match.group("body").splitlines():
            transition = re.search(r"\b([A-Za-z][A-Za-z0-9]*)\s+-->\s+([A-Za-z][A-Za-z0-9]*)", line)
            if transition:
                states.update(transition.groups())

    for heading in ("Stable States", "Transient States", "Blocked States"):
        section = re.search(
            rf"### {re.escape(heading)}\n(?P<body>.*?)(?:\n### |\n## |\Z)",
            graph_text,
            flags=re.S,
        )
        if section:
            for state in re.findall(r"^- `([A-Za-z][A-Za-z0-9]*)`:", section.group("body"), flags=re.M):
                states.add(state)

    states.discard("Any")
    return states


def events_from_markdown(graph_text: str) -> set[str]:
    events: set[str] = set()
    for token in re.findall(r"`([A-Z][A-Z0-9_]*(?:\*)?)`", graph_text):
        if token not in {"CH", "SRC"} and not re.fullmatch(r"CH[0-9]+", token):
            events.add(token)

    return events


def first_two_fields(entries: list[str]) -> set[tuple[str, str]]:
    pairs: set[tuple[str, str]] = set()
    for entry in entries:
        fields = entry.split("|")
        if len(fields) >= 2:
            pairs.add((fields[0], fields[1]))
    return pairs


def main() -> int:
    graph_text = require_file(GRAPH)
    legacy_text = require_file(LEGACY_GRAPH)
    contract_text = require_file(CONTRACT)
    adr_text = require_file(ADR)
    registry_text = require_file(REGISTRY)
    workflow_text = require_file(WORKFLOW)
    agents_text = require_file(AGENTS)

    if "Canonical source: `docs/rt/playback_state_graph.md`" not in legacy_text:
        fail("Legacy playback state graph file must point to the canonical graph.")

    contract = parse_simple_yaml_lists(contract_text)
    missing_keys = REQUIRED_KEYS.difference(contract)
    if missing_keys:
        fail(f"YAML contract is missing required key(s): {', '.join(sorted(missing_keys))}")

    contract_states = set(contract["stable_states"]) | set(contract["transient_states"])
    missing_states = states_from_markdown(graph_text).difference(contract_states)
    if missing_states:
        fail(f"YAML contract is missing graph state(s): {', '.join(sorted(missing_states))}")

    contract_events = set(contract["events"])
    missing_events = events_from_markdown(graph_text).difference(contract_events)
    if missing_events:
        fail(f"YAML contract is missing graph event(s): {', '.join(sorted(missing_events))}")

    missing_context = REQUIRED_CONTEXT_FIELDS.difference(contract["required_context_fields"])
    if missing_context:
        fail(f"YAML contract is missing context field(s): {', '.join(sorted(missing_context))}")

    rejected_pairs = first_two_fields(contract["rejected_transitions"])
    missing_rejections = REQUIRED_REJECTIONS.difference(rejected_pairs)
    if missing_rejections:
        formatted = ", ".join(f"{source}|{event}" for source, event in sorted(missing_rejections))
        fail(f"YAML contract is missing rejected transition(s): {formatted}")

    for required in (
        "Playback State Graph Compliance Note",
        "docs/rt/playback_state_graph.md",
        "docs/rt/playback_state_graph_contract.yaml",
    ):
        if required not in workflow_text:
            fail(f"Codex workflow is missing playback state graph rule text: {required}")
        if required not in agents_text:
            fail(f"AGENTS.md is missing playback state graph rule text: {required}")

    for required in (
        "ADR 0019",
        "docs/rt/playback_state_graph.md",
        "docs/rt/playback_state_graph_contract.yaml",
    ):
        if required not in adr_text and required != "ADR 0019":
            fail(f"ADR is missing required reference: {required}")
        if required not in registry_text:
            fail(f"Audio surface registry is missing required playback graph reference: {required}")

    print("Playback state graph contract check passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
