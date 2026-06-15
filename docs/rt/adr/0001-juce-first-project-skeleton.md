# ADR-0001: JUCE-First Project Skeleton

Status:

- accepted

Date:

- 2026-06-13

## Context

Wave Relay is planned as a macOS JUCE utility, but this checkout previously contained only planning docs, guardrails, and `Source/rt` plus `Source/ui` README files. Phase 1 needs a buildable project skeleton before any audio callback, file playback, device enumeration, metering, routing, SRC, sidecar parsing, or telemetry implementation begins.

## Options Considered

- Generate a JUCE GUI app skeleton through Projucer and keep all product audio implementation blocked until later realtime milestones.
- Create only scripts and defer the `.jucer`, leaving build scripts blocked.
- Hand-author an Xcode project without a `.jucer`.
- Add an audio application skeleton immediately with an audio callback.

## Decision

Use a Projucer-owned JUCE GUI application skeleton as the project source of truth. The first skeleton contains a placeholder window only and does not add audio modules, an audio device manager, an audio callback, playback, metering, routing, telemetry, or sidecar parsing.

The `.jucer` remains the source of truth for generated Xcode project structure. Future C++ source additions must keep the `.jucer` and generated `Builds/MacOSX` project consistent.

## Consequences

- The Debug and Release build scripts can discover one generated Xcode project and one intended scheme.
- Product audio work remains blocked until future milestones add a Reuse Decision, registry updates, tests, and callback-safety audit.
- Generated Xcode files are derived from the `.jucer`; they should be regenerated through Projucer after project structure changes.

## Real-Time Impact

No realtime audio path is introduced. No callback exists. No code is reachable from an audio thread.

## Reuse Decision

- Feature: JUCE project skeleton and local build/test harness.
- Existing project pattern searched: current scripts, `AGENTS.md`, `docs/rt`, and Projucer instructions.
- JUCE pattern searched: Projucer `.jucer`, generated Xcode project, JUCE GUI app skeleton, `AudioAppComponent`, `AudioProcessor`, `prepareToPlay`, `getNextAudioBlock`, and `processBlock`.
- Realtime library index terms searched: `JUCE`, `CoreAudio`, `AudioAppComponent`, `AudioProcessor`, `prepareToPlay`, `getNextAudioBlock`, `processBlock`, `Decision: use`, `Decision: study`, `Decision: manual-review`, and `Decision: avoid`.
- Preferred approach: use JUCE/Projucer project generation and existing build-script conventions.
- Rejected approaches: hand-editing only Xcode source lists, adding product behavior during scaffolding, or adding callback code before Phase 2.

## Dependency And License Status

The skeleton uses JUCE modules from `/Users/jeremyguillory/Documents/vibecode-JUCE/modules`. The shared realtime library index notes that JUCE 8+ is AGPL-3.0/commercial; closed-source distribution requires an appropriate commercial JUCE license or another compliant licensing path. No external dependency was added.

## Tests And Verification

- Projucer resave must generate `Builds/MacOSX`.
- `scripts/build_debug_macos.sh`
- `scripts/build_release_macos.sh`
- `scripts/run_tests.sh`
- `scripts/generate_test_fixtures.sh`
- `scripts/check_rt_audio.sh`

## Supersedes Or Superseded By

- none
