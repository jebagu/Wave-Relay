# ADR 0012: Read-Only Sidecar Metadata Display

Date: 2026-06-14

## Status

Accepted

## Context

Wave Relay needs useful metadata display for source inspection, but sidecar metadata must not make playback fragile or silently change routing. Phase 12 requires JSON, XML, and YAML sidecar coverage, invalid-sidecar warnings, unknown-field tolerance, missing album-art placeholder behavior, channel-label display, and proof that sidecar channel mapping does not mutate 1:1 routing.

Metadata parsing is file I/O and parser work. It is forbidden in the audio callback.

## Decision

Use a UI-side `MetadataSidecar` model:

- JSON is parsed with JUCE `JSON` into `juce::var`.
- XML is parsed with JUCE `XmlDocument`.
- YAML is limited to a flat read-only `key: value` display format for this release.
- Album art remains a path reference; missing files display a placeholder warning and no image decode is attempted.
- Channel labels are display-only and do not write into `PlaybackPreparation` or `PlaybackEngine`.
- Unknown fields are counted and ignored.
- Invalid sidecars warn without blocking generic playback.

No new parser dependency is added in Phase 12.

## Consequences

- Parser dependency/license status remains the existing JUCE dependency only.
- YAML support is intentionally narrow and not a general configuration parser.
- Rich YAML, embedded artwork, image decode, and metadata-driven routing require a future ADR.
- The audio callback remains free of parsing, filesystem checks, image work, and metadata lookup.

## Verification

- `tests/ui/MetadataSidecarTest.cpp`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- Debug build
- Release build
