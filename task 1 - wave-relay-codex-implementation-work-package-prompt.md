# Codex Task: Turn the Wave Relay PRD into a slow, safe, methodical implementation work package

You are working in the Wave Relay repository.

Your job is NOT to implement Wave Relay yet.

Your job is to read the PRD and supporting realtime-audio docs, then create a very slow, very safe, very methodical implementation work package that can be executed in small Codex tasks later.

Wave Relay is a JUCE-based macOS real-time audio application. It must be built with extreme respect for real-time audio constraints. Do not improvise custom audio infrastructure when JUCE, existing project patterns, or proven libraries already solve the problem.

## Source documents to locate and read first

Before writing the work package, locate and read:

1. The current Wave Relay PRD.
2. The Sonic Sphere FEY 30.1 production audio format reference.
3. The realtime audio code library index.
4. `AGENTS.md`, if present.
5. `docs/rt/realtime_contract.md`, if present.
6. `docs/rt/thread_map.md`, if present.
7. `docs/rt/audio_surface_registry.md`, if present.
8. Existing build scripts and test scripts, if present.

Search the repo if paths are not obvious.

Do not modify source code in this task.

## Output file to create

Create this file:

`docs/work-packages/wave-relay-implementation-work-package.md`

If the folder does not exist, create it.

This file must be a complete build work package for Wave Relay.

It must be written so a future Codex session can execute one small milestone at a time.

## Tone and discipline

The work package must be conservative, explicit, slow, and test-heavy.

Assume Codex has a tendency to improvise. The work package must prevent that.

Use this principle:

"Nothing enters the real-time audio path until it has a reuse decision, an architecture decision, a registry entry, tests, and an audit gate."

The work package must be designed to make the app boring, reliable, inspectable, and eventually excellent.

## Product summary to preserve

Wave Relay is a flexible WAV playback utility for macOS.

Core behavior:

1. Play a single interleaved WAV-family file.
2. Play multi-mono folders.
3. Support readable source files with any source channel count.
4. 1:1 output uses at most 32 channels.
5. Source channels above 32 are ignored for 1:1 output, with a visible warning.
6. Mono downmix includes all readable source channels, including channels above 32.
7. Output can target any Core Audio device.
8. Sonic Sphere production target is a 32-channel program meter: 30 full-range speakers plus two LFE channels.
9. Sonic Sphere/Dante production path normally uses Dante Virtual Soundcard or another Dante/Core Audio device.
10. Always show a 32-channel program meter.
11. Always show a mono downmix meter.
12. These meters are always visible regardless of the selected output device, output channel count, output mode, DVS state, local monitor state, or mono/1:1 mode.
13. First basic release should not implement a dedicated custom SRC engine.
14. JUCE is preferred for SRC when SRC is added.
15. Do not block playback solely because sample rates differ if a correct JUCE SRC path exists.
16. Show status indicators such as native rate, SRC on, SRC unavailable, and not bit-perfect.
17. Provide global volume control.
18. Bit-perfect status must be explicit and should only claim bit-perfect when playback is unmodified.
19. Basic sidecar metadata support is read-only.
20. Sidecar formats: YAML, JSON, XML.
21. Sidecar priority: metadata, album art path, channel mapping.
22. Album art is path-referenced, not embedded.
23. UI should show basic metadata by default and allow expanding a tray to show all metadata.
24. Future telemetry should publish metadata and meter levels to other apps through a safe non-realtime path, possibly shared memory first and UDP/network as a sidecar mirror later.
25. Built-in 32-channel channel-walk generator belongs on the roadmap.
26. Local web UI for LAN control belongs on the roadmap.
27. LFE generation belongs on the roadmap, including exporting generated LFE as a separate mono WAV at the source sample rate and duration.
28. Validation report export should be CSV-first.
29. Inspection-only solo/mute may be added later, but must be disabled or clearly separated from production 1:1 Sonic Sphere playback.

## Hard realtime rules

The work package must repeatedly enforce these rules.

The audio callback, `processBlock`, `getNextAudioBlock`, and anything reachable from them must not:

1. Allocate memory.
2. Free memory.
3. Resize containers.
4. Open, read, write, stat, or scan files.
5. Log, print, or format strings.
6. Parse JSON, YAML, XML, manifests, sidecars, metadata, or filenames.
7. Use `std::mutex`, `std::lock_guard`, `std::unique_lock`, blocking locks, condition variables, waits, sleeps, joins, futures, or async tasks.
8. Call UI code.
9. Call `MessageManager`.
10. Call network APIs.
11. Perform IPC setup.
12. Touch the filesystem.
13. Use Objective-C or Swift runtime calls.
14. Reconfigure devices.
15. Reconfigure sample rate.
16. Create or destroy readers.
17. Create or destroy resamplers.
18. Create or destroy ring buffers.
19. Allocate meter arrays.
20. Generate reports.
21. Generate waveform summaries.
22. Decode files from disk unless the chosen JUCE pattern explicitly handles that safely outside the real-time callback.

Permitted real-time operations are limited to:

1. Bounded audio buffer reads and writes.
2. Bounded DSP on preallocated state.
3. Bounded gain multiplication.
4. Bounded mono summing/downmix math.
5. Bounded meter peak/RMS/clip/non-finite accounting.
6. Reads and writes of atomics.
7. Preallocated lock-free queue operations.
8. Preallocated latest-value telemetry publication.
9. Simple branch logic.
10. Prepared JUCE audio source processing only if audited and accepted.
11. No hidden allocation, no hidden lock, no hidden file I/O.

## Anti-reinvention policy

The work package must require a Reuse Decision before every milestone that touches audio.

Reuse preference order:

1. Existing project pattern.
2. JUCE built-in or JUCE idiom.
3. Approved library from the realtime audio code library index.
4. Study-only reference for architecture or algorithm understanding.
5. Custom code only if trivial, bounded, and justified.

Do not allow custom implementations of these without explicit approval:

1. WAV reader.
2. BWF/RF64/BW64 reader.
3. Transport.
4. File decoder.
5. SRC engine.
6. Ring buffer.
7. Lock-free queue.
8. Seqlock/latest-value slot.
9. CoreAudio backend abstraction.
10. Plugin parameter system.
11. Meter ballistics beyond simple bounded math.
12. LUFS or true-peak.
13. Waveform renderer/analyzer.
14. Metadata parser, if an approved parser already exists.
15. Network telemetry transport.

## Required Reuse Decision format

For every implementation milestone in the work package, include this section:

### Reuse Decision Required

Feature:
Existing project pattern to search:
JUCE pattern to search:
Realtime library index terms to search:
Preferred approach:
Rejected approaches:
License/dependency status:
Callback reachability:
Preparation required outside callback:
Operations forbidden in callback:
Tests required:
Audit required before next milestone:

## Required registry behavior

The work package must require `docs/rt/audio_surface_registry.md`.

If it does not exist, the work package must include a milestone to create it before audio implementation begins.

Every audio-affecting component must have or update a registry entry.

Registry entries must include:

1. Name.
2. Purpose.
3. Status.
4. Files.
5. Thread ownership.
6. Callback reachability.
7. Reuse decision.
8. Real-time risk.
9. Dependencies.
10. Preparation required outside callback.
11. Tests.
12. Manual verification.
13. Known risks.

## Required audit cadence

The work package must include recurring real-time audio audits.

At minimum, include an audit gate:

1. Before any source-code implementation begins.
2. After setting up build/test/guardrail scripts.
3. After the first audio callback or audio kernel exists.
4. After device enumeration/output selection exists.
5. After test-tone or channel-walk infrastructure exists.
6. After file loading exists, before playback is connected.
7. After playback is connected.
8. After 32-channel and mono meters exist.
9. After mono downmix exists.
10. After metadata/sidecar parsing exists.
11. After volume and bit-perfect indicators exist.
12. Before any release candidate.
13. After every third implementation milestone, even if none of the above was triggered.
14. After any change touching the callback, `Source/rt`, transport, buffers, meters, output routing, device selection, sample-rate behavior, or telemetry.

Each audit gate must require:

1. Trace all audio callback entry points.
2. Trace all code reachable from the callback.
3. Confirm no banned operations are reachable.
4. Confirm the callback remains thin.
5. Confirm all allocation happens outside callback.
6. Confirm all file I/O happens outside callback.
7. Confirm all metadata parsing happens outside callback.
8. Confirm all UI work happens outside callback.
9. Confirm all telemetry publication from callback is bounded and preallocated.
10. Confirm all meters publish through safe handoff.
11. Confirm `audio_surface_registry.md` is updated.
12. Confirm `thread_map.md` is updated if ownership changed.
13. Run guardrail scanner.
14. Run build.
15. Run relevant tests.
16. Summarize pass/fail and top risks.
17. Stop if audit fails.

## Required testing style

Every milestone must include exact tests.

Use categories:

1. Build tests.
2. Static guardrail tests.
3. Unit tests.
4. Audio callback stress tests.
5. Fixture tests.
6. Device enumeration tests.
7. Meter correctness tests.
8. File loading tests.
9. Multi-mono alignment tests.
10. Mono downmix tests.
11. Routing tests.
12. SRC-status tests.
13. Metadata/sidecar tests.
14. UI smoke tests.
15. Manual listening tests.
16. BlackHole 32/64-channel tests where available.
17. Dante/DVS manual production gate tests where available.

The work package must explicitly state that DVS/Sonic Sphere physical output cannot be proven by local automated tests alone. Local meters, source meters, output-bus meters, CoreAudio device visibility, Dante subscriptions, and physical speaker output are separate truths.

## Minimum test fixtures to require

The work package must require creation of deterministic test fixtures, generated by scripts where possible:

1. Silence mono WAV.
2. 1 kHz mono sine.
3. Stereo sine with different amplitudes per channel.
4. 32-channel interleaved WAV where each channel has a unique frequency or pulse pattern.
5. 33-channel or wider WAV to verify channels above 32 are ignored for 1:1 output but included in mono downmix.
6. Multi-mono folder with 32 aligned mono files.
7. Multi-mono folder with mismatched sample counts, expected failure.
8. Multi-mono folder with mixed bit depths, expected failure.
9. Multi-mono folder with mixed sample rates, expected failure or explicit compatibility behavior depending on PRD.
10. Valid sidecar YAML.
11. Valid sidecar JSON.
12. Valid sidecar XML.
13. Invalid sidecar file, expected warning not crash.
14. Sidecar with album art path.
15. Sidecar with missing album art path, expected placeholder.
16. File with bEXT/iXML metadata if feasible.
17. File with no metadata, expected graceful basic display.
18. Sample-rate mismatch fixture to verify SRC status indicators.
19. Clip fixture to verify clip indicators.
20. Non-finite sample fixture if supported by the internal float test harness.
21. 32-channel channel-walk fixture.

## Required work package structure

Write the work package with these sections:

1. Overview.
2. Non-negotiable engineering principles.
3. Source documents read.
4. Definitions.
5. Threading model.
6. Audio surface registry policy.
7. Reuse decision policy.
8. Real-time audit cadence.
9. Test fixture plan.
10. Build and guardrail infrastructure plan.
11. Figma UI prototyping branch.
12. Implementation roadmap.
13. Release gates.
14. Manual Dante/Sonic Sphere production gate.
15. Risks and mitigations.
16. Codex execution rules.

## Figma UI prototyping branch

Include a separate milestone called:

"Figma UI prototype branch"

This milestone must not block backend/audio safety work, but it should happen before serious UI implementation.

The milestone should produce a separate handoff prompt for a Figma chat.

The Figma prototype brief must specify:

1. Single-window professional utility.
2. Always-visible 32-channel meter.
3. Always-visible mono downmix meter.
4. File/source information area.
5. Transport controls.
6. Device/output status.
7. Native rate / SRC ON / SRC unavailable / not bit-perfect indicators.
8. Global volume control.
9. Validation warning banner.
10. Basic metadata panel.
11. Expandable full metadata tray.
12. Album art placeholder.
13. Channel mapping display.
14. Roadmap placeholders for channel walk, validation report, local web UI, telemetry, and LFE generation.
15. No per-channel faders in production mode.
16. Inspection-only solo/mute must be visually separated from production 1:1 mode if present in future designs.

The work package should tell Codex to create:

`docs/ui/figma-prototype-brief.md`

and a copy/paste Figma prompt inside that file.

Do not attempt to call Figma from Codex in this task.

## Implementation roadmap requirements

The roadmap must be very slow and broken into small milestones.

Each milestone must include:

1. Purpose.
2. Files likely touched.
3. Reuse Decision Required.
4. Implementation notes.
5. Tests to add.
6. Tests to run.
7. Manual verification.
8. Real-time audit requirement.
9. Stop conditions.

Use roughly this milestone order, but refine it based on the actual PRD and repo:

### Phase 0: Documentation and safety scaffolding only

Milestone 0.1: Locate PRD and supporting docs.
Milestone 0.2: Create or update `AGENTS.md` with anti-reinvention and real-time rules.
Milestone 0.3: Create or update `docs/rt/audio_surface_registry.md`.
Milestone 0.4: Create or update `docs/rt/thread_map.md`.
Milestone 0.5: Create or update `docs/rt/realtime_contract.md`.
Milestone 0.6: Create `docs/adr` and ADR template.
Milestone 0.7: Add initial ADR for JUCE-first architecture.
Milestone 0.8: First real-time audio audit, documentation-only.

No product code in Phase 0.

### Phase 1: Build and guardrail infrastructure

Milestone 1.1: Confirm JUCE project builds on macOS.
Milestone 1.2: Add build script.
Milestone 1.3: Add real-time banned-call scanner.
Milestone 1.4: Add test runner script.
Milestone 1.5: Add fixture generation script scaffold.
Milestone 1.6: Add CI/local checklist if appropriate.
Milestone 1.7: Real-time audit gate.

Tests:
- Clean Debug build.
- Clean Release build if feasible.
- Guardrail scanner passes.
- Test runner executes even if no tests exist yet.
- No source behavior changes.

### Phase 2: Minimal audio kernel with silence only

Milestone 2.1: Create `Source/rt/AudioKernel`.
Milestone 2.2: Make audio callback thin.
Milestone 2.3: Audio kernel outputs silence.
Milestone 2.4: Add callback stress harness for silence processing.
Milestone 2.5: Real-time audit gate.

Tests:
- Build.
- Guardrail scanner.
- Audio callback stress over block sizes 16, 32, 64, 128, 256, 512, 1024, 2048.
- Sample rates 44.1, 48, 96 if harness supports them.
- No allocations in callback as far as tooling can detect.
- No banned symbols in callback path.
- Manual app launch.

### Phase 3: Device enumeration and output status

Milestone 3.1: Use JUCE device enumeration.
Milestone 3.2: Show Core Audio device list.
Milestone 3.3: Detect output channel count using reliable CoreAudio/JUCE path.
Milestone 3.4: Show selected device, sample rate, buffer size, output channel count.
Milestone 3.5: Add DVS-friendly status detection by name only, not proof.
Milestone 3.6: Real-time audit gate.

Tests:
- Built-in output device detected.
- Any external/Core Audio device detected if present.
- BlackHole 32/64-channel detection if installed.
- DVS detection if installed.
- Device list refresh does not touch callback.
- Changing device pauses or safely reinitializes audio.
- Output channel count displayed.
- Guardrail scanner.
- Build.

### Phase 4: Internal test signal and channel-walk foundation

Milestone 4.1: Add internal test tone generator behind debug/development flag.
Milestone 4.2: Add internal 32-channel channel-walk generator as test infrastructure.
Milestone 4.3: Route channel walk through the same program bus that playback will use.
Milestone 4.4: Add tests that prove exactly one channel is active at a time.
Milestone 4.5: Real-time audit gate.

Tests:
- 32-channel channel walk produces expected channel sequence.
- Channel 1 through 32 each emit unique test signal or timed pulse.
- Silence elsewhere.
- No allocation in processing.
- Guardrail scanner.
- Build.
- Optional BlackHole capture test if available.

### Phase 5: Fixture generation

Milestone 5.1: Generate mono/stereo/32-channel/33-channel WAV fixtures.
Milestone 5.2: Generate aligned multi-mono fixtures.
Milestone 5.3: Generate invalid multi-mono fixtures.
Milestone 5.4: Generate metadata/sidecar fixtures.
Milestone 5.5: Generate clip/level fixtures.
Milestone 5.6: Real-time audit gate, because fixtures must not affect runtime path.

Tests:
- Fixture generator deterministic.
- Re-running fixture generator gives same files or documented stable outputs.
- Fixtures are small enough for repo or stored under ignored generated-test-fixtures path.
- Invalid fixtures fail validation in later tests.
- No product code changes unless necessary.

### Phase 6: Source loading and validation, no playback yet

Milestone 6.1: Load single interleaved WAV-family source using JUCE readers first.
Milestone 6.2: Load multi-mono folder using JUCE readers first.
Milestone 6.3: Validate source channel count.
Milestone 6.4: Validate multi-mono alignment, sample rate, bit depth, duration, and file count.
Milestone 6.5: Reject mixed bit depths in multi-mono folders.
Milestone 6.6: Report channels above 32.
Milestone 6.7: Do not connect loaded files to playback yet.
Milestone 6.8: Real-time audit gate.

Tests:
- Valid single WAV loads.
- Valid 32-channel WAV loads.
- Valid 33-channel WAV loads with above-32 warning.
- Valid multi-mono folder loads.
- Mismatched sample counts fail.
- Mixed bit depths fail.
- Mixed sample rates follow PRD behavior.
- Invalid files fail gracefully.
- Metadata parsing not in callback.
- File I/O not in callback.
- Build.
- Guardrail scanner.

### Phase 7: Playback preparation and buffer architecture

Milestone 7.1: Define playback preparation layer.
Milestone 7.2: Define the prepared program bus model: 32 channels, 30 full-range plus LFE 1 and LFE 2.
Milestone 7.3: Define mono downmix bus model.
Milestone 7.4: Define ring/prebuffer strategy or approved JUCE transport strategy.
Milestone 7.5: Do not play user files yet unless tests prove safety.
Milestone 7.6: Real-time audit gate.

Tests:
- Prepared source state created off callback.
- Seek/reset state created off callback.
- Buffer ownership clear.
- Thread map updated.
- Registry updated.
- Build.
- Guardrail scanner.

### Phase 8: 1:1 playback for first 32 channels

Milestone 8.1: Connect validated source to prepared playback engine.
Milestone 8.2: Implement 1:1 output for channels 1 through 32.
Milestone 8.3: Ignore source channels above 32 in 1:1 mode with visible warning.
Milestone 8.4: Unused output channels are silent.
Milestone 8.5: Audio callback remains thin.
Milestone 8.6: Real-time audit gate.

Tests:
- 32-channel fixture routes 1:1.
- 33-channel fixture outputs only channels 1 through 32 in 1:1 mode.
- Channels above 32 do not affect 1:1 output.
- Output channels beyond active program are silent.
- Sample alignment maintained.
- Stress playback over multiple block sizes.
- Seek stress test.
- Stop/start stress test.
- Build.
- Guardrail scanner.
- Optional BlackHole capture.

### Phase 9: Always-visible meters

Milestone 9.1: Add 32-channel program meter telemetry.
Milestone 9.2: Add mono downmix meter telemetry.
Milestone 9.3: Keep both meters always visible in UI regardless of output mode or output device.
Milestone 9.4: Implement peak and clip indicators first.
Milestone 9.5: Add ballistics only if safe and prepared outside callback.
Milestone 9.6: Publish from audio side using bounded atomics/latest-value handoff.
Milestone 9.7: UI reads meters on timer/display cadence.
Milestone 9.8: Real-time audit gate.

Tests:
- 32-channel meter shows correct active channel for channel walk.
- Mono meter shows activity when any readable source channel is active.
- Mono meter includes source channels above 32.
- UI meter update does not run from callback.
- Clip fixture triggers clip indicator.
- Silence fixture shows silence.
- Banned-call scanner.
- Build.
- Stress meter update at playback for at least 10 minutes if feasible.

### Phase 10: Mono downmix playback mode

Milestone 10.1: Implement mono downmix bus.
Milestone 10.2: Include all readable source channels, including channels above 32.
Milestone 10.3: Output mono to local monitor route according to PRD.
Milestone 10.4: No stereo downmix.
Milestone 10.5: Real-time audit gate.

Tests:
- Mono downmix from mono source.
- Mono downmix from stereo source.
- Mono downmix from 32-channel source.
- Mono downmix from 33-plus-channel source includes above-32 channels.
- Known amplitude fixture gives expected mono result.
- No clipping unless source math predicts it.
- Meters match downmix bus.
- Build.
- Guardrail scanner.

### Phase 11: Global volume and bit-perfect/SRC indicators

Milestone 11.1: Add global volume control.
Milestone 11.2: Volume must be smoothed and real-time safe.
Milestone 11.3: Add bit-perfect status.
Milestone 11.4: Add native-rate, SRC ON, SRC unavailable, and not-bit-perfect indicators.
Milestone 11.5: No dedicated custom SRC engine in basic release.
Milestone 11.6: JUCE is preferred for SRC when roadmap SRC is implemented.
Milestone 11.7: Do not block playback solely because of sample-rate mismatch if a correct JUCE SRC path exists.
Milestone 11.8: Real-time audit gate.

Tests:
- Volume at unity can preserve bit-perfect status if all other conditions qualify.
- Non-unity volume shows not bit-perfect.
- Mono downmix shows not bit-perfect.
- SRC ON shows not bit-perfect.
- Mismatched sample rate fixture shows appropriate status.
- No custom SRC code added.
- No external SRC dependency added.
- Build.
- Guardrail scanner.

### Phase 12: Basic metadata and sidecar read-only support

Milestone 12.1: Read basic bEXT/iXML if available through approved readers.
Milestone 12.2: Read sidecar YAML, JSON, and XML outside callback.
Milestone 12.3: Show basic metadata by default.
Milestone 12.4: Add expandable full metadata tray.
Milestone 12.5: Add album art placeholder.
Milestone 12.6: Support album art path reference only.
Milestone 12.7: Support channel mapping from sidecar where present.
Milestone 12.8: Do not be strict unless safety or routing would be compromised.
Milestone 12.9: Real-time audit gate.

Tests:
- YAML sidecar parsed.
- JSON sidecar parsed.
- XML sidecar parsed.
- Missing sidecar is not fatal.
- Malformed sidecar warns but does not crash.
- Missing album art path shows placeholder.
- Existing album art path displays or records path.
- Channel mapping displayed.
- No metadata parser reachable from callback.
- Build.
- Guardrail scanner.

### Phase 13: Timeline, transport polish, previous/next

Milestone 13.1: Timeline display.
Milestone 13.2: Seek interaction.
Milestone 13.3: Previous/next navigation within folder.
Milestone 13.4: Keyboard shortcuts.
Milestone 13.5: Real-time audit gate.

Tests:
- Play.
- Pause.
- Stop.
- Seek while stopped.
- Seek while playing.
- Previous/next skips compatible files.
- Invalid next file warns gracefully.
- No callback allocations during seek.
- Build.
- Guardrail scanner.

### Phase 14: Validation report CSV

Milestone 14.1: Define validation report schema.
Milestone 14.2: Export CSV only.
Milestone 14.3: Include source path, source type, channel count, ignored channels, mono-downmix inclusion, sample rate, bit depth, duration, sidecar status, device status, SRC status, bit-perfect status, warnings.
Milestone 14.4: Real-time audit gate.

Tests:
- CSV generated for valid source.
- CSV generated for invalid source where possible.
- CSV escapes commas/quotes/newlines.
- Report generation never touches callback.
- Build.
- Guardrail scanner.

### Phase 15: Release-candidate hardening

Milestone 15.1: Long-run playback test.
Milestone 15.2: Memory growth test.
Milestone 15.3: Device disconnect/reconnect test.
Milestone 15.4: Invalid input fuzz-ish test.
Milestone 15.5: BlackHole 32/64-channel capture test.
Milestone 15.6: Final real-time audit.
Milestone 15.7: Release checklist.

Tests:
- 1 hour playback if feasible.
- 100 load/unload cycles.
- 100 play/pause/seek cycles.
- 100 source switches.
- Memory does not grow materially.
- UI remains responsive.
- No guardrail failures.
- No audit failures.
- Known limitations documented.

### Phase 16: Manual Dante/Sonic Sphere production gate

This is not fully automatable.

Define a manual gate requiring:

1. Wired gigabit Dante network.
2. Dante Virtual Soundcard or Dante/Core Audio device running and visible.
3. Device exposes at least 32 output channels.
4. Dante Controller shows expected sample rate and clock domain.
5. Dante subscriptions/routes are configured and exported.
6. Wave Relay sees the device with correct output channel count.
7. 32-channel channel walk is played.
8. Each Dante transmit channel is confirmed.
9. Physical speaker or trusted capture verification confirms channel identity.
10. Meters, CoreAudio visibility, and Dante route state are not treated as physical speaker proof by themselves.
11. Results are saved in a manual validation report.

## Roadmap section

The work package must include roadmap items after the basic release:

1. JUCE-based SRC compatibility playback.
2. Built-in user-facing 32-channel channel-walk generator.
3. Local web UI for LAN control.
4. Telemetry publication to other apps, preferably shared-memory/latest-value first, UDP/network only as a sidecar mirror.
5. Meter ballistics refinement.
6. Read-only advanced metadata display.
7. Waveform overview generated off audio thread.
8. Timecode ruler when metadata exists.
9. Inspection-only solo/mute, separated from production 1:1 mode.
10. LFE generation if no LFE exists.
11. Export generated LFE as separate mono WAV at source sample rate and source duration.
12. PDF validation report only after CSV is stable.
13. RF64/BW64 robustness review using JUCE first, external libraries only if JUCE is insufficient.

## Stop conditions

The work package must tell future Codex sessions to stop immediately if:

1. The build fails and the cause is not obvious.
2. The guardrail scanner fails.
3. A real-time audit fails.
4. The audio callback gains product logic.
5. A new dependency is proposed without license review.
6. Codex wants to implement a custom reader, transport, queue, SRC engine, or metadata parser without approval.
7. A feature requires changing the threading model without updating docs and registry.
8. A test fixture cannot prove the expected behavior.
9. A manual Dante/Sonic Sphere result contradicts local meter or device status.

## Final response required from this task

After creating `docs/work-packages/wave-relay-implementation-work-package.md`, report:

1. Files created or changed.
2. Source documents found.
3. Whether `AGENTS.md` already exists and whether the work package recommends changes to it.
4. Whether `audio_surface_registry.md` exists.
5. Any missing documents.
6. Any assumptions made.
7. The first three implementation tasks to run after the work package is reviewed.
8. Confirmation that no product source code was changed.
