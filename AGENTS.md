# Global Agent Notes

## Local Hosting

- For every locally hosted web project, use a stable project-name path in the URL instead of giving the user a bare host and port.
- Preferred local URL shape: `http://127.0.0.1:<port>/<ProjectName>/`
- Prefer readable IPv4 localhost links over bracketed IPv6 URLs.
- Pin each project's dev server port where practical, ideally with strict-port behavior, so the local URL stays permanent for that project.
- Record the permanent local URL in that project's `AGENTS.md`.
- If a pinned port is occupied, stop the stale server or report the conflict; do not silently move the project to a new URL unless the user approves the new permanent URL.
- Current local web surface: none.

# Codex Project Rules

This is a JUCE real-time audio project seed for Wave Relay.

## Project Structure

- The `.jucer` file is the project source of truth for Projucer project structure once it exists.
- Do not add, rename, or remove C++ source files only inside Xcode.
- If new C++ files are added, keep the `.jucer` file and `Builds/MacOSX` project consistent.
- Prefer using Projucer resave if available.
- Do not implement large rewrites. Prefer small, reviewable steps.
- This checkout has a Projucer-owned JUCE app at `WaveRelay.jucer`, generated Xcode files under `Builds/MacOSX`, app ownership in `Source/Main.cpp`, a callback host in `Source/WaveRelayAudioComponent.*`, and a silence-only realtime kernel in `Source/rt/AudioKernel.*`.
- Treat product audio beyond silence output as blocked until the relevant milestone adds a Reuse Decision, registry update, tests, and callback-safety audit.

## Projucer Resave

- Verified Projucer app path: `/Users/jeremyguillory/Documents/vibecode-JUCE/Projucer.app`.
- Do not run `Projucer.app/Contents/MacOS/Projucer` directly for CLI resaves from Codex if direct launch is known to abort on this Mac.
- Prefer LaunchServices with `open --args` when that is the verified local path.

Resave command template:

```sh
open -n -W -F \
  --stdout /private/tmp/projucer-resave.out \
  --stderr /private/tmp/projucer-resave.err \
  "/Users/jeremyguillory/Documents/vibecode-JUCE/Projucer.app" \
  --args --resave "/absolute/path/to/ProjectName/ProjectName.jucer"
```

- After any Projucer resave, inspect `git diff --stat` before building or committing.
- No Projucer resave is required for README-only `Source/rt` and `Source/ui` folder setup.

## Build And Guardrail Scripts

- Debug build: `scripts/build_debug_macos.sh`.
- Release build: `scripts/build_release_macos.sh`.
- Test harness: `scripts/run_tests.sh`.
- Fixture generator placeholder: `scripts/generate_test_fixtures.sh`.
- Realtime guardrail: `scripts/check_rt_audio.sh`.
- Playback graph contract guardrail: `scripts/check_playback_state_graph_contract.py`.
- Generated build products under `Builds/MacOSX/build/` are ignored.

## App Launch Discipline

- If Codex launches Wave Relay for the user, first kill every older running `Wave Relay` process from this checkout, then launch exactly one fresh app instance.
- Before launch, confirm the build number that should appear in the GUI. Script-built apps display `v<version> build <build-number> (<configuration>)`; the build scripts print that same build number before invoking Xcode.
- After launch, verify the running `Wave Relay` process list and report the surviving PID and build number.

## Real-Time Audio Rules

- All real-time audio code must live in `Source/rt` once that folder exists.
- Audio callback code must be thin and delegate to the real-time kernel.
- Real-time code must not allocate memory, lock mutexes, perform file I/O, log, call UI code, use networking, parse JSON/XML, touch the filesystem, wait on condition variables, or call the MessageManager.
- UI code must not be called from the audio thread.
- File loading, decoding, waveform analysis, and slow work must happen outside the audio thread.

## Playback State Graph Contract

- Canonical graph: `docs/rt/playback_state_graph.md`.
- Machine-readable contract: `docs/rt/playback_state_graph_contract.yaml`.
- ADR: `docs/rt/adr/0019-playback-state-graph-contract.md`.
- Guardrail: `scripts/check_playback_state_graph_contract.py`.
- Any task touching playback state, transport controls, source lifecycle, output mode, playlist navigation, seek, or playback/status labels must include a Playback State Graph Compliance Note before implementation and in the final response.
- The compliance note must say whether the change conforms to the canonical graph, whether the YAML contract/tests/guardrails were updated, and why no realtime callback behavior was introduced.
- The graph governs UI/background intent, state display, and policy labels only. It must not be used to justify parser, decoder, transport, SRC, source-lifetime, file I/O, or warning-formatting work inside the audio callback.
- Any future deviation from the graph requires updating the Markdown graph, YAML contract, validation guardrail, tests, registry, and, for significant changes, a superseding ADR.

<!-- BEGIN: RT_AUDIO_REUSE_AND_REGISTRY_POLICY -->

## Realtime Audio Reuse And Registry Policy

This repository contains JUCE real-time audio code. Codex must not improvise new audio infrastructure when a JUCE primitive, an existing project pattern, or a proven external library already solves the problem.

The default policy is reuse-first:

1. Prefer existing project code and established local patterns.
2. Prefer JUCE built-ins, JUCE tutorials, and JUCE idioms.
3. Prefer approved libraries and standards from `docs/rt/realtime-audio-code-library-index.md` or the linked shared index path named there.
4. Treat study-only references as architectural or algorithmic references only.
5. Write custom code only after documenting why the existing options are insufficient.

A simple, boring, proven implementation is preferred over a clever custom implementation.

Plausible custom real-time audio code is not acceptable merely because it compiles.

## Required Reuse Gate Before Audio Work

Before editing code for any task that touches audio, DSP, transport, file playback, metering, routing, buffering, thread handoff, telemetry, device I/O, plugin parameters, `Source/rt`, `processBlock`, `getNextAudioBlock`, `prepareToPlay`, or `releaseResources`, Codex must produce a Reuse Decision.

The Reuse Decision must answer:

1. What exact audio problem is being solved?
2. Does this repository already have a pattern for it?
3. Does JUCE already provide a class, tutorial, module, or idiom for it?
4. Does `docs/rt/realtime-audio-code-library-index.md` or the linked shared index path named there list a relevant `Decision: use`, `Decision: study`, `Decision: manual-review`, or `Decision: avoid` item?
5. What search terms were used?
6. What existing implementation or library is preferred?
7. What license applies?
8. Is the candidate safe for the real-time path?
9. What must be prepared outside the audio callback?
10. What is forbidden inside the audio callback for this feature?
11. If custom code is proposed, why is it unavoidable?
12. What tests or guardrails will prove this did not introduce real-time risk?

Do not implement audio code until this Reuse Decision is complete.

## Required Searches Before Audio Implementation

For every audio-related implementation, Codex must search all three areas:

1. Search the local project for an existing pattern.
2. Search JUCE classes, JUCE tutorials, and JUCE modules.
3. Search `docs/rt/realtime-audio-code-library-index.md` and, when it is a pointer file, the linked shared index path named there.

Required index search concepts include:

- `Decision: use`
- `Decision: study`
- `Decision: manual-review`
- `Decision: avoid`
- `Search keys`
- `JUCE`
- `AudioTransportSource`
- `AudioFormatReaderSource`
- `AudioFormatManager`
- `BufferingAudioSource`
- `TimeSliceThread`
- `ProcessorChain`
- `SmoothedValue`
- `BallisticsFilter`
- `AudioProcessorValueTreeState`
- `SliderAttachment`
- `ButtonAttachment`
- `AudioBuffer`
- `AbstractFifo`
- `FloatVectorOperations`
- `Decibels`
- `SPSC`
- `seqlock`
- `lock-free`
- `latest value`
- `VU`
- `PPM`
- `LUFS`
- `R128`
- `BS.1770`
- `true peak`
- `dBTP`
- `SRC`
- `resampler`
- `FFT`
- `spatial`
- `VBAP`
- `DBAP`
- `MBAP`
- `SOFA`
- `HRTF`
- `CoreAudio`

Codex must include actual search terms in the Reuse Decision.

## Reuse Preference Order

### Tier 1: Existing Project Patterns

Use an existing local pattern before adding a new abstraction.

If a feature already has an entry in `docs/rt/audio_surface_registry.md`, update that entry rather than creating a parallel system.

### Tier 2: JUCE Built-Ins And Idioms

Use JUCE first when the problem is a normal JUCE problem.

Preferred JUCE patterns include:

- File playback: `AudioFormatManager`, `AudioFormatReader`, `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, and `TimeSliceThread`.
- Audio callback lifecycle: `prepareToPlay`, `getNextAudioBlock`, `processBlock`, and `releaseResources`.
- DSP chains: `juce::dsp::ProcessorChain`, `juce::dsp::Gain`, `juce::dsp::Oscillator`, JUCE filters, JUCE convolution, and JUCE oversampling.
- Parameters and plugin state: `AudioProcessorValueTreeState`, raw parameter values, `SliderAttachment`, and `ButtonAttachment`.
- Gain and parameter smoothing: `SmoothedValue`, `applyGainRamp`, or another established JUCE smoothing pattern.
- Meter ballistics: `juce::dsp::BallisticsFilter` or a documented one-pole equivalent.
- Buffer math: `AudioBuffer`, `dsp::AudioBlock`, `FloatVectorOperations`, and `Decibels`.
- FIFO/indexing primitives: `AbstractFifo` where appropriate.

Do not create custom alternatives to these unless the Reuse Decision explains why JUCE is unsuitable.

### Tier 3: Approved Libraries And Standards From The Local Index

If JUCE does not solve the problem cleanly, prefer libraries and standards marked `Decision: use` in `docs/rt/realtime-audio-code-library-index.md` or the linked shared index path named there.

Do not add a new dependency without explicit approval if the license is GPL, AGPL, LGPL, commercial, unknown, or marked `manual-review`.

### Tier 4: Study-Only References

Study-only code may be read for architecture, algorithms, and tests, but must not be copied or mechanically translated into this repository.

Treat these as study-only unless explicitly approved:

- GPL or AGPL code.
- Unknown-license code.
- Libraries marked `Decision: study`, `Decision: manual-review`, or `Decision: avoid`.
- Large framework internals whose license is incompatible with the project.
- Spatial rendering references such as SpatGRIS, IEM Plugin Suite, SPARTA, SoundScape Renderer, CPannix, meterbridge, Tracktion Engine, FFTW, KFR, Rubber Band, Soundpipe, and STK unless the local index and license review explicitly allow direct use.

### Tier 5: Custom Code

Custom code is allowed only when at least one of these is true:

- The operation is trivial bounded math, such as linear gain, sample peak scanning, dBFS conversion, clipping count, non-finite sample count, or a simple preverified one-pole smoother.
- JUCE has no appropriate primitive.
- The local library index has no suitable `Decision: use` candidate.
- Available libraries are unsuitable because of license, dependency weight, callback safety, platform support, latency, or maintenance risk.
- The custom code is a thin adapter around a proven library or JUCE class.

## Hard Ban On Custom Reimplementation Without Approval

Codex must not create custom implementations of the following without explicit approval:

- Audio file player.
- Transport.
- File decoder.
- Resampler.
- FFT.
- Convolution engine.
- Ring buffer.
- Lock-free queue.
- Seqlock/latest-value slot.
- Plugin parameter system.
- UI-to-audio parameter attachment system.
- LUFS or EBU R128 loudness meter.
- True-peak meter.
- VU or PPM ballistics.
- Gain smoothing system.
- Spatial renderer.
- VBAP, DBAP, MBAP, ambisonic, HRTF, or SOFA engine.
- Multichannel device enumeration layer.
- CoreAudio backend abstraction.
- Telemetry transport.
- Shared-memory transport.
- JSON/config parser.

Use JUCE, existing project code, or an approved library/pattern first.

## Audio Surface Registry Requirement

Every task touching audio must update `docs/rt/audio_surface_registry.md`.

The registry is a current-state inventory, not a changelog. Update existing entries instead of appending historical noise.

## ADR Requirement For Significant Audio Decisions

If a task makes an architecturally significant audio decision, add an ADR under `docs/rt/adr`.

Do not create ADRs for trivial edits that do not change structure, quality attributes, dependency policy, or hard-to-reverse decisions.

## Required Final Response For Audio Tasks

When finishing any audio-related task, Codex must report:

1. Files changed.
2. Registry entries added or updated.
3. Reuse Decision summary.
4. JUCE classes or external libraries used.
5. Why no custom reinvention was introduced.
6. Real-time impact.
7. Callback-safety status.
8. Dependency/license status.
9. Tests run.
10. Guardrails run.
11. Any uncertainty or unverified assumptions.

<!-- END: RT_AUDIO_REUSE_AND_REGISTRY_POLICY -->

## Task Requirements

- Every task touching audio must include a real-time impact note.
- Every task touching audio must update `docs/rt/thread_map.md` if thread ownership changes.
- Before finalizing a task, run the available build and guardrail scripts.

## How To Respond

- Summarize files changed.
- Summarize real-time impact.
- State whether the build passed.
- State whether the real-time guardrail script passed.
- Mention any uncertainty or anything not verified.

## Work Slice Closeout

- End every work slice with a short closeout that says: `Just finished prompt X`.
- Include what the human should test next.
- Give clear human test instructions: what to do, what to look for, and what would count as a problem.
- State the next slice as: `Next work slice is Y of Z`.
- State the total number of slices as: `Total slices: Z`.
