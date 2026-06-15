# ADR-0005: Deterministic Fixtures Outside Runtime

Status:

- accepted

Date:

- 2026-06-13

## Context

Phase 5 needs deterministic WAV and sidecar fixtures for future source-loading and validation tests. The project does not yet have product file loading, source validation, playback, sidecar parsing, or fixture consumers. Fixture generation must stay outside the app runtime and outside the audio callback.

The work package also requires deterministic reruns, manifest verification, expected-failure fixtures, and a clear fixture path audit.

## Options Considered

- Generate small PCM WAV and sidecar fixtures with Python standard-library tooling outside app runtime.
- Use JUCE `WavAudioFormat` / `AudioFormatWriter` in a fixture tool.
- Add `libsndfile`.
- Commit generated binary fixtures directly.
- Generate fixtures from app/runtime/callback code.

## Decision

Use `scripts/generate_test_fixtures.py` through `scripts/generate_test_fixtures.sh`.

The generator uses Python standard-library `wave`, `hashlib`, and `json` only as developer/test tooling. It writes generated fixture files under ignored `tests/fixtures/generated/`, then writes tracked manifest docs under `docs/fixtures/`.

The generator verifies WAV metadata, hashes every file, writes a stable manifest, and performs a stability check by generating a second temporary fixture set and comparing manifests.

## Consequences

- Fixture binaries are reproducible but not committed.
- Future tests can regenerate fixtures locally and validate hashes/metadata.
- No product dependency is added before source loading exists.
- The fixture manifest and behavior table are reviewable in Git.
- Future source-loading tests can consume valid and expected-failure fixture paths without inventing ad hoc files.

## Real-Time Impact

No runtime or callback code changed. Fixture generation performs file I/O, hashing, WAV writing, and sidecar writing only in scripts/tests. All fixture work is forbidden in the audio callback.

## Reuse Decision

- Feature: deterministic WAV and sidecar fixture generation.
- Existing project pattern searched: `scripts/`, `tests/`, existing fixture script scaffold, `docs/rt/audio_surface_registry.md`, and the work package fixture list.
- JUCE pattern searched: `WavAudioFormat`, `AudioFormatWriter`, `AudioFormatManager`, `AudioBuffer`, and writer metadata APIs.
- Realtime library index terms searched: `AudioBuffer`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: generated fixtures outside app runtime, no product dependency, ignored binary output plus tracked manifest docs.
- Rejected approaches: embedding generated binaries without approval, generating fixtures from callback/runtime code, adding `libsndfile`, adding a custom product decoder, or adding JUCE audio writer code to the app target for this slice.

## Dependency And License Status

No runtime dependency was added. Python standard-library tooling is used only for local generation and verification. `libsndfile` is listed as usable off-callback in the shared index, but is unnecessary for simple PCM fixture generation here.

## Tests And Verification

- `scripts/generate_test_fixtures.sh`
- `scripts/generate_test_fixtures.sh --verify-only`
- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `git diff --check`

## Supersedes Or Superseded By

- Builds on ADR-0001 through ADR-0004.
- Future source-loading ADRs may add JUCE reader usage or fixture consumers, but should keep fixture generation outside runtime paths.
