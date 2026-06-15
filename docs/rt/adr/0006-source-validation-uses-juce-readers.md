# ADR 0006: Source Validation Uses JUCE Readers Before Playback

Status: accepted

Date: 2026-06-13

## Context

Phase 6 needs single WAV-family and multi-mono folder validation before any playback connection exists. Validation must inspect file readability, channel counts, sample frames, sample rate, bit depth, deterministic multi-mono ordering, and expected failure states. It must not connect readers to the audio callback or create transport/buffering infrastructure.

The work package requires JUCE readers first, rejects custom WAV parsing, rejects `libsndfile` for the basic release unless JUCE fails required cases, and forbids file I/O in the callback.

## Decision

Use `juce::AudioFormatManager` and `juce::AudioFormatReader` in `Source/ui/SourceValidation.*` for validation only.

The validator:

- accepts readable WAV-family single files through JUCE readers,
- reports source channels, 1:1 routed channel count, ignored channels above CH032, sample frames, sample rate, and bit depth,
- validates multi-mono folders only when files use deterministic contiguous `CH###` names,
- rejects mismatched sample counts, mixed bit depths, and mixed sample rates until SRC alignment exists,
- returns warnings instead of connecting playback state.

## Alternatives Considered

- Custom WAV parser: rejected because JUCE already provides reader metadata and the project policy forbids custom file decoder/parser infrastructure without a specific need.
- `libsndfile`: rejected for this phase because JUCE covers the generated fixture cases and adding an LGPL file-I/O dependency would require broader approval and integration work.
- `AudioFormatReaderSource` / `AudioTransportSource` / `BufferingAudioSource`: rejected for this phase because playback preparation and callback-safe buffering are Phase 7 and Phase 8 work.
- File validation in the callback: rejected by the realtime rules.

## Reuse Decision

- Feature: single WAV-family and multi-mono source validation.
- Existing project pattern searched: `Source/ui`, fixture generator, `scripts/run_tests.sh`, `docs/rt/audio_surface_registry.md`, and generated fixture docs.
- JUCE pattern searched: `AudioFormatManager`, `AudioFormatReader`, `WavAudioFormat`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`.
- Realtime library index terms searched: `JUCE`, `AudioFormatManager`, `AudioFormatReader`, `libsndfile`, `WAV`, `BWF`, `RF64`, `BW64`, and `CoreAudio`.
- Preferred approach: JUCE readers for metadata validation only.
- Rejected approaches: custom WAV parser, adding `libsndfile`, creating playback transport, or doing file work in callback-reachable code.
- License/dependency status: JUCE AGPLv3/commercial dependency expanded with `juce_audio_formats`; no external dependency added.
- Callback reachability: none.
- Preparation required outside callback: file open, folder scan, reader creation, validation, metadata discovery.
- Operations forbidden in callback: all file, reader, metadata, directory, warning-formatting, and validation work.
- Tests required: generated fixture validation tests, realtime guardrail, Debug build, Release build, and callback-safety audit.
- Audit required before next milestone: file-loading audit before playback preparation.

## Consequences

- Phase 6 can test real JUCE reader behavior against deterministic fixtures.
- The app still produces silence only.
- No source reader is owned by the audio thread.
- Future UI loading must add a progress/cancel or background-worker plan before broad user-facing scans.
- Future playback phases must add separate Reuse Decisions for reader lifetime, transport, read-ahead, buffering, SRC, routing, and callback handoff.

## Verification

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- Callback-symbol and forbidden-operation audit before closing Phase 6.
