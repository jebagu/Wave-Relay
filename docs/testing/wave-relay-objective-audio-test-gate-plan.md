# Wave Relay Objective Audio Test Gate Plan

Purpose: give Codex a repeatable, objective test plan for Wave Relay at each implementation gate. This guide translates the shared Sonic Sphere kernel-testing toolkit into Wave Relay-specific automated evidence requirements.

This is a test-planning document only. It does not add code, scripts, fixtures, dependencies, or runtime behavior.

## Source Materials

- `wave-relay-prd-juce-src-roadmap.md`
- `docs/work-packages/wave-relay-implementation-work-package.md`
- `docs/rt/realtime_contract.md`
- `docs/rt/audio_surface_registry.md`
- `docs/rt/thread_map.md`
- `/Users/jeremyguillory/Documents/vibecode-projects/All-projects-assets/sonic-sphere-kernel-testing-tools.md`
- `/Users/jeremyguillory/Documents/vibecode-projects/All-projects-assets/realtime-audio-family-standards/docs/testing/realtime-performance-gates.md`
- `/Users/jeremyguillory/Documents/vibecode-projects/All-projects-assets/realtime-audio-family-standards/docs/testing/callback-safety-test-plan.md`

## Testing Doctrine

Every gate must produce separate evidence for:

1. Functional correctness.
2. Real-time callback safety.
3. Performance headroom.
4. Source/device/routing truth.
5. Evidence boundaries.

Passing ordinary unit tests is not enough. A gate can only pass when callback-reachable work has zero observed allocation, zero blocking waits, zero deadline misses, bounded work per callback, and objective output evidence for the feature being introduced.

Local automated tests can prove file parsing, buffer math, meter publication, status logic, and virtual-device output capture. They cannot prove physical Sonic Sphere speaker output. Physical channel identity remains a manual production gate.

## Preferred Tool Roles

Use these tools by role, not by habit:

- SoX: deterministic signal generation, per-channel `stats`, RMS/peak/clip/DC checks, spectrograms.
- Python plus `numpy` and `soundfile`: CI-friendly fixture generation, golden-audio comparison, per-channel diff, tolerance checks, manifest verification.
- ffmpeg `astats`: secondary per-channel RMS/peak/DC analysis and cross-check against SoX.
- DeltaWave: manual null comparison when automated diff fails or when alignment/phase/level questions need deeper inspection.
- WavDiff: optional WAV null comparison if available; useful for reports but not a required macOS CI dependency.
- AudioDiff web: quick manual comparison only, not CI evidence.
- museval and ViSQOLAudio: optional perceptual checks, not release blockers for Wave Relay basic gates unless a future ADR makes them required.
- Xcode Instruments or equivalent allocation tracking: callback allocation evidence.
- Thread Sanitizer: non-performance race detection outside realtime timing runs.
- Existing project scripts: `scripts/check_rt_audio.sh`, `scripts/run_tests.sh`, `scripts/build_debug_macos.sh`, `scripts/build_release_macos.sh`, and `scripts/generate_test_fixtures.sh`.

## Global Objective Metrics

Every audio callback gate should report:

- sample rate;
- block-size set;
- input channel count;
- output channel count;
- active mode;
- fixture identity and hash when available;
- p50 callback duration;
- p95 callback duration;
- p99 callback duration;
- maximum observed callback duration;
- deadline miss count;
- callback allocation count;
- callback deallocation count;
- callback blocking lock/wait count;
- non-finite sample count;
- clip count;
- route mismatch behavior;
- test duration;
- exact device or virtual device used.

Minimum pass criteria:

- callback allocations: 0;
- callback deallocations: 0;
- callback blocking locks/waits: 0;
- callback file I/O: 0;
- callback logging/string formatting/UI calls/networking/parsing: 0;
- deadline misses: 0;
- no NaN or infinity propagates to output;
- route mismatch fails before arming playback;
- telemetry or meter overload never delays audio;
- all local claims are labeled by proof lane.

## Proof Lanes

Use these labels in every gate report:

- `Unit-proven`: pure model/kernel tests passed without device dependency.
- `Fixture-proven`: deterministic fixture generation and verification passed.
- `Render-proven`: offline/in-memory output comparison passed.
- `Virtual-device-proven`: BlackHole or equivalent capture passed.
- `Device-visible`: Core Audio can see a target device and its reported stream configuration.
- `Dante-visible`: DVS/Dante device appears locally; this is not route or speaker proof.
- `Dante-routed`: Dante Controller routing was verified and exported.
- `Speaker-proven`: physical speaker or trusted capture identity was verified on-site.

Never collapse these labels. Meters, Core Audio visibility, and Dante subscriptions are useful evidence, but none of them alone prove physical speaker output.

## Gate 0: Documentation And Safety Scaffolding

Goal: prove the project has the right safety documents before product behavior changes.

Automated evidence:

- Run the realtime guardrail scanner.
- Check that `docs/rt/audio_surface_registry.md`, `docs/rt/thread_map.md`, and `docs/rt/realtime_contract.md` exist.
- Check that the shared realtime library index pointer is readable.
- Check that this plan and the work-package phase list agree on gate names.
- Check that no new audio behavior was introduced by documentation work.

Objective pass criteria:

- Guardrail scanner passes.
- Registry and thread map do not contradict each other.
- No callback-reachable source change is included in a documentation-only gate.
- Documentation lists evidence boundaries for local, Dante, and physical proof.

Artifacts to keep:

- guardrail output;
- `git diff --stat`;
- source documents read list;
- Reuse Decision for documentation-only work.

## Gate 1: Build And Guardrail Infrastructure

Goal: make build, test, fixture, and scanner execution repeatable before deeper audio behavior.

Automated evidence:

- Debug build result.
- Release build result when feasible.
- Test runner result, even if the suite is still thin.
- Fixture generator dry run or scaffold result.
- Realtime guardrail scanner result.
- Projucer/Xcode project consistency check when source files change.

Objective pass criteria:

- Debug build passes.
- Release build passes or has a documented environment blocker.
- Guardrail scanner passes.
- Test runner exits clearly and fails on real failures.
- Fixture script never becomes a runtime dependency.
- Generated build products remain ignored.

Artifacts to keep:

- build logs;
- test logs;
- scanner output;
- fixture manifest or scaffold confirmation;
- `git diff --stat` after Projucer resave.

## Gate 2: Minimal Audio Kernel With Silence Only

Goal: prove the first callback boundary is thin and silence-only.

Automated evidence:

- In-memory callback stress over block sizes 16, 32, 64, 128, 256, 512, 1024, and 2048.
- Sample rates 44100, 48000, and 96000 where the harness supports them.
- Output buffer scan for peak, RMS, DC offset, clip count, and non-finite count.
- Allocation and blocking review/instrumentation for callback-reachable code.
- Guardrail scanner.

Objective pass criteria:

- Output peak is exactly silence or within the documented float-zero tolerance.
- Per-channel RMS is silence.
- No clips.
- No non-finite samples.
- Zero callback allocations/deallocations.
- Zero callback locks/waits.
- Zero deadline misses under the stress harness.
- Callback delegates to the realtime kernel and does not perform UI/file/device work.

Artifacts to keep:

- block-size matrix;
- sample-rate matrix;
- per-channel silence stats;
- callback timing summary.

## Gate 3: Device Enumeration And Output Status

Goal: prove device facts are collected outside the callback and are not overclaimed.

Automated evidence:

- Device model tests using built-in output and mocked/snapshotted device facts.
- Channel-count status tests for insufficient, sufficient, and high-channel devices.
- Core Audio stream-configuration proof path for 30/31/32-channel counts when available.
- Guardrail scanner proving no device query reaches callback.

Objective pass criteria:

- Built-in output is reported with plausible output channel count.
- Insufficient-channel status blocks 1:1 arming before playback.
- High-channel count is based on stream configuration or a documented reliable API path, not a layout name alone.
- DVS name detection is labeled only as device visibility.
- No Core Audio query, refresh, or reconfiguration is callback reachable.

Artifacts to keep:

- device snapshot;
- selected device name;
- sample rate;
- buffer size;
- output channel count;
- DVS/BlackHole presence label if applicable.

## Gate 4: Internal Test Signal And Channel-Walk Foundation

Goal: prove deterministic internal routing signals before user-file playback.

Automated evidence:

- Channel-walk render test for CH001 through CH032.
- Per-channel SoX/Python-style stats on rendered buffers.
- Test that exactly one expected channel is active during each step.
- Test that inactive channels remain silent.
- Test that signal level stays below the declared peak.
- Stress test across the standard block-size matrix.

Objective pass criteria:

- Every step has one and only one active program channel.
- Active channel identity matches the expected step.
- Inactive channels are silent within tolerance.
- No non-finite samples.
- No callback allocation, lock, file I/O, logging, UI call, or parsing.
- Channel walk is gated as test infrastructure and not hidden product playback.

Artifacts to keep:

- channel-step table;
- worst inactive-channel leakage;
- active-channel RMS/peak table;
- block-size stress summary.

## Gate 5: Fixture Generation

Goal: produce deterministic source material for every later gate outside runtime code.

Automated evidence:

- Fixture generator run.
- Fixture manifest verification.
- Hash/stability check for generated outputs.
- SoX or Python per-channel stats for signal fixtures.
- Negative fixture verification for expected failures.

Required objective fixtures:

- silence mono WAV;
- 1 kHz mono sine;
- stereo sine with different amplitudes per channel;
- 32-channel interleaved WAV with unique frequency or pulse identity per channel;
- 33-channel or wider WAV;
- aligned 32-file multi-mono folder;
- mismatched-count multi-mono folder;
- mixed-bit-depth multi-mono folder;
- mixed-sample-rate multi-mono folder;
- sample-rate mismatch fixtures at 44.1, 48, and 96 kHz;
- clip fixture;
- non-finite float harness fixture if supported outside WAV storage;
- valid JSON/XML/YAML sidecars when parser support exists;
- invalid sidecar expected-warning fixture.

Objective pass criteria:

- Regenerating fixtures produces the same manifest or explicitly documented expected drift.
- 32-channel identity fixtures show unique measurable identity per channel.
- Failure fixtures are recognized as failures by their manifests.
- No fixture generation code is reachable from the audio callback.

Artifacts to keep:

- fixture manifest;
- fixture behavior table;
- per-channel stats for key audio fixtures;
- failure-fixture expected-result list.

## Gate 6: Source Loading And Validation, No Playback Yet

Goal: prove files and folders are validated off the audio thread before playback can be connected.

Automated evidence:

- Single-file load validation for mono, stereo, 32-channel, and 33-channel fixtures.
- Multi-mono validation for aligned 32-file fixture.
- Negative tests for mismatched sample counts, mixed bit depths, mixed sample rates, ambiguous ordering, invalid file, and unsupported source.
- Metadata discovery tests that prove parsing is off callback.
- Guardrail scanner.

Objective pass criteria:

- Valid fixtures produce source type, sample rate, bit depth, duration, channel count, and warning state.
- 33-channel or wider sources report ignored-channel implications for 1:1 and inclusion implications for mono downmix.
- Mixed bit depths are rejected.
- Mismatched sample counts are rejected for 1:1.
- Ambiguous ordering is rejected or marked as requiring confirmation.
- Invalid inputs fail gracefully with no crash.
- Reader creation and file I/O are not callback reachable.

Artifacts to keep:

- validation matrix;
- expected-failure report;
- source metadata snapshot;
- callback reachability audit note.

## Gate 7: Playback Preparation And Buffer Architecture

Goal: prove ownership and preparation boundaries before file-backed playback enters the callback.

Automated evidence:

- Prepared state lifecycle tests.
- Source arming/disarming tests.
- Seek/reset preparation tests.
- Underrun-to-silence behavior tests.
- Ownership tests proving callback consumes prepared state only.
- Guardrail scanner.

Objective pass criteria:

- Reader creation, source validation, seek preparation, and buffer allocation happen outside callback.
- Callback sees only bounded prepared state.
- Underrun or invalid prepared state outputs silence and visible status.
- No custom transport, ring buffer, lock-free queue, or decoder appears without ADR approval.
- Thread map identifies owner for prepared state, UI state, and audio consumption.

Artifacts to keep:

- preparation state transition table;
- underrun behavior report;
- callback ownership summary;
- ADR link for the chosen playback architecture.

## Gate 8: 1:1 Playback For First 32 Channels

Goal: prove deterministic 1:1 program routing for CH001 through CH032.

Automated evidence:

- Render 32-channel identity fixture through the 1:1 path and compare output channel identity.
- Render 33-channel fixture and prove channel 33 does not affect 1:1 output.
- Verify unused output channels are silent.
- Verify insufficient output count blocks arming before playback.
- Start/stop/seek stress tests.
- SoX/Python-style per-channel RMS/peak checks.
- Optional BlackHole 32/64 capture when installed.

Objective pass criteria:

- CH001 input appears only on output 1; repeat through CH032/output 32.
- No hidden remap.
- No hidden gain.
- No above-32 contribution in 1:1 output.
- Unused outputs are silent.
- Devices with insufficient output channels cannot start 1:1 playback.
- Callback remains bounded and free of file I/O, allocation, locks, logging, formatting, and UI calls.

Artifacts to keep:

- channel identity matrix;
- worst crosstalk/leakage value;
- 33-channel ignore proof;
- insufficient-device block proof;
- optional virtual-device capture stats.

## Gate 9: Always-Visible Meters

Goal: prove program and mono meter values are correct enough for diagnostic truth, without treating them as physical output proof.

Project note: meter accuracy should be verified with data, not visual judgment. Build or reuse deterministic fixtures with known per-channel RMS, peak, clip count, non-finite count, and silence/activity expectations, then compare the published meter snapshots and UI display-model strings against those golden values with explicit tolerances.

Automated evidence:

- Golden-fixture comparison for source RMS and peak per channel, including steady sine, stepped tone, silence, low-level below-gate activity, and channel-walk cases.
- Meter tests for silence, single-channel activity, 32-channel channel walk, clip fixture, and non-finite handling.
- Mono meter tests proving above-32 source contribution is included where expected.
- UI display model tests for dB formatting, silence label, clip count, non-finite count, and fixed 32-slot program surface.
- Timer/display-cadence polling proof for UI side.
- Stress test showing meter publication does not allocate, block, or backpressure audio.

Objective pass criteria:

- Program meter has exactly 32 visible slots.
- Mono meter is always present.
- Published RMS and peak values match fixture expectations within documented linear and dB tolerances after the RMS ballistic settling window.
- Silence fixture shows silence.
- Active channel fixture updates only the expected program meter slot.
- Clip fixture increments clip evidence.
- Non-finite input is counted or safely suppressed according to the implemented policy.
- Mono meter includes readable source channels above 32.
- Meter publication uses bounded latest-value/atomic style handoff only.
- UI never draws or formats from callback.

Artifacts to keep:

- meter correctness matrix;
- golden fixture manifest with expected RMS/peak/clip/non-finite values and tolerances;
- UI snapshot/model output;
- publication timing/overload report;
- warning that meters are local software evidence only.

## Gate 10: Mono Downmix Playback Mode

Goal: prove mono monitor output is deterministic and includes all readable source channels.

Automated evidence:

- Mono fixture downmix expected-output test.
- Stereo different-amplitude fixture expected-output test.
- 32-channel identity fixture expected-output test.
- 33-channel or wider fixture proving above-32 inclusion.
- Output-channel silence test proving only output channel 1 is active unless a future ADR changes policy.
- SoX/Python rendered-output RMS/peak comparison.

Objective pass criteria:

- Mono mode outputs to channel 1 only by default.
- Output channels above channel 1 are silent.
- All finite readable source channels contribute to mono downmix, including channels above 32.
- No stereo downmix appears.
- No hidden normalization, bass management, or SRC appears.
- Mono mode is marked not bit-perfect.
- Callback remains bounded and preallocated.

Artifacts to keep:

- downmix formula statement;
- expected-vs-actual output stats;
- above-32 inclusion proof;
- not-bit-perfect status proof.

## Gate 11: Global Volume And Bit-Perfect/SRC Indicators

Goal: prove master gain smoothing and truth-status indicators do not lie.

Automated evidence:

- Unity gain 1:1 native-rate status test.
- Non-unity gain status test.
- Mono mode status test.
- Source/device sample-rate mismatch status test.
- SRC unavailable/status tests.
- Ramp/smoothing output test that checks for discontinuities or clicks by max sample delta where practical.
- Post-gain meter test.
- Callback allocation and blocking evidence for gain path.

Objective pass criteria:

- Bit-perfect is true only for prepared, 1:1, native-rate, unity-volume playback with no active SRC.
- Non-unity volume is not bit-perfect.
- Mono mode is not bit-perfect.
- SRC ON and SRC unavailable states are explicit.
- Sample-rate mismatch never silently plays at the wrong speed or pitch.
- Smoothing uses JUCE or an approved pattern, not custom reinvention.
- Gain smoothing does not allocate or reconfigure in callback.

Artifacts to keep:

- status truth table;
- gain ramp stats;
- meter-before/after expectation note;
- SRC claim boundary.

## Gate 12: Basic Metadata And Sidecar Read-Only Support

Goal: prove metadata and sidecars improve inspection without affecting realtime playback safety.

Automated evidence:

- Valid sidecar tests for each supported parser.
- Invalid sidecar warning test.
- Unknown-field tolerance test.
- Missing album art placeholder test.
- Channel-label display test.
- Test proving sidecar channel mapping does not silently alter 1:1 routing.
- Guardrail scanner proving parsing and image/path work are not callback reachable.

Objective pass criteria:

- Metadata and sidecars are read-only.
- Invalid sidecars warn without blocking generic playback unless safety/routing requires blocking.
- Unknown fields are tolerated.
- Album art references remain path references unless a future approved image path is added.
- Parser dependency licenses are documented before use.
- No parser, filesystem scan, image decode, or metadata lookup is callback reachable.

Artifacts to keep:

- sidecar parse matrix;
- warning text snapshot;
- dependency/license note;
- routing non-mutation proof.

## Gate 13: UI Composition And Figma-Informed Layout

Goal: prove the UI exposes truth without crossing realtime boundaries.

Automated evidence:

- UI state model tests for device status, source status, meters, output mode, bit-perfect/SRC state, warnings, and validation report readiness.
- Smoke launch test.
- Snapshot or geometry tests where available to confirm meters are always visible.
- Timer polling test for meter updates.
- Guardrail scanner.

Objective pass criteria:

- 32-channel program meter is always visible.
- Mono meter is always visible.
- Warnings are visible for insufficient outputs, ignored channels, SRC/not-bit-perfect, invalid sidecars, and missing hardware proof.
- UI reads snapshots/display models only.
- UI does not call callback-owned mutable state directly.
- No UI work is callback reachable.

Artifacts to keep:

- UI smoke result;
- state-model matrix;
- visual/snapshot evidence if available;
- boundary audit note.

## Gate 14: Validation Report And CSV-First Diagnostics

Goal: prove Wave Relay can export source/device/status truth as data.

Automated evidence:

- CSV schema tests.
- CSV escaping tests.
- Export tests for source path, source type, channel count, ignored-channel count, mono-inclusion status, sample rate, bit depth, duration, sidecar status, device status, SRC status, bit-perfect status, warnings, and proof lane.
- Test that export uses non-realtime snapshots.
- Guardrail scanner.

Objective pass criteria:

- CSV has stable headers.
- Values are sourced from non-realtime validation/status models.
- Export never runs in callback.
- Evidence lane labels are present where useful.
- Export does not claim Dante routing or speaker proof unless those gates have evidence.

Artifacts to keep:

- sample CSV;
- schema/version note;
- export test result.

## Gate 15: Local Multichannel Qualification

Goal: prove local 32-channel behavior with virtual or available Core Audio devices before Dante/Sonic Sphere claims.

Automated evidence:

- Built-in output mono downmix test.
- Stereo/headphone mono downmix test if available.
- BlackHole 32/64-channel capture test if installed.
- 32-channel 1:1 identity capture using the virtual device.
- 33-channel ignore/inclusion capture where practical.
- SoX/Python per-channel stats on captured files.
- Long-run local playback/capture stress at intended block sizes.

Objective pass criteria:

- Built-in/stereo monitor path works in mono mode.
- BlackHole capture, if available, proves channel identity for CH001-CH032.
- Captured inactive channels are silent within tolerance.
- Captured active channels match expected identity.
- Local capture is labeled `Virtual-device-proven`, not `Dante-routed` or `Speaker-proven`.
- No route mismatch can arm playback silently.

Artifacts to keep:

- capture device identity;
- capture file stats;
- channel identity matrix;
- local qualification label;
- exact unavailable-device notes when BlackHole or other virtual devices are absent.

## Gate 16: Manual Dante/Sonic Sphere Production Gate

Goal: separate automatable local readiness from on-site production proof.

Automated preflight evidence:

- Debug or release build result from the exact candidate build.
- Full test suite result.
- Guardrail scanner result.
- Device visibility snapshot.
- DVS/Core Audio channel-count snapshot if DVS is installed.
- 32-channel fixture and channel-walk readiness.

Manual evidence that must be collected on-site:

- Wired Dante network confirmation.
- DVS or Dante/Core Audio device visible and selected.
- Dante Controller sample rate and clock-domain confirmation.
- Dante routing/subscription export.
- Wave Relay output channel-count confirmation.
- Channel walk played through the intended route.
- Per-channel identity verified by physical speaker observation or trusted capture.
- 30-minute soak at production buffer size.
- Any clock warning, route mismatch, missing subscription, or channel mismatch logged as a stop condition.

Objective pass criteria:

- Automated preflight passes before manual session starts.
- Dante route export matches expected channel map.
- Each channel identity is confirmed.
- Physical/capture proof exists before any `Speaker-proven` claim.
- Meters and device visibility are not used as substitutes for physical/capture proof.

Artifacts to keep:

- Dante Controller route export;
- channel-walk checklist;
- photos/screenshots/logs as appropriate;
- soak result;
- final proof-lane label.

## Gate 17: Release Candidate Hardening

Goal: prove the basic release is stable without adding late infrastructure.

Automated evidence:

- Clean Debug build.
- Clean Release build if feasible.
- Full test suite.
- Fixture verification.
- Realtime guardrail scanner.
- Callback timing summary for implemented callback paths.
- Allocation/blocking evidence for callback paths.
- Long-duration local soak.
- Memory growth check.
- Invalid input sweep.
- Device disconnect/reconnect test where available.
- BlackHole capture gate if claiming multichannel local readiness.
- DVS/Dante manual gate if claiming Dante readiness.
- Sonic Sphere physical gate if claiming speaker readiness.

Objective pass criteria:

- All implemented audio surfaces have current registry entries.
- All callback-reachable code has current thread-map ownership.
- No unresolved callback-safety uncertainty.
- No missing dependency/license review.
- No failed guardrail.
- No unverified production claim.
- Release label is one of: `Local-ready`, `Multichannel-ready`, `Dante-ready`, or `Speaker-proven`, with evidence matching the label.

Artifacts to keep:

- release test bundle;
- full test matrix;
- performance report;
- proof-lane summary;
- known limitations.

## Objective Audio Comparison Rules

Use golden/reference comparisons when a deterministic expected output exists.

Preferred automated comparison:

- Read reference and output as float.
- Assert sample rate equality.
- Assert shape equality unless the expected behavior intentionally changes channel count.
- Calculate per-channel RMS difference relative to reference RMS.
- Report worst channel.
- Fail the gate when the worst channel exceeds the documented tolerance.

Default tolerance policy:

- Silence and inactive-channel tests should use exact zero where implementation guarantees clearing; otherwise define a very small float tolerance in the test record.
- Identity routing should be bit-identical or within float-copy tolerance.
- Kernel/reference null comparisons can use the Sonic Sphere toolkit convention of worse-than `-80 dB` relative difference as failure, but Wave Relay should tighten this for simple copy/silence paths.
- Meters should compare displayed model values to expected block peaks, clip counts, and non-finite counts, not to perceptual loudness.

## Performance Report Template

Every callback-adjacent gate report should include:

- Gate:
- Build:
- Commit or working-tree label:
- Sample rates:
- Block sizes:
- Source fixture:
- Output device or render target:
- Channels in:
- Channels out:
- Mode:
- p50 callback duration:
- p95 callback duration:
- p99 callback duration:
- Max callback duration:
- Deadline misses:
- Callback allocations:
- Callback deallocations:
- Callback locks/waits:
- File I/O reachable from callback:
- Logging/UI/networking/parsing reachable from callback:
- Clips:
- Non-finite samples:
- Worst inactive-channel leakage:
- Worst output/reference delta:
- Route mismatch behavior:
- Proof lane:
- Result:
- Blockers:

## Stop Rules

Stop the current gate if any of these occur:

- guardrail scanner fails;
- callback allocation or blocking is observed;
- callback file I/O, logging, UI access, networking, parser work, or device query is reachable;
- deadline misses occur under the declared stress matrix;
- channel identity is ambiguous;
- insufficient output channels can arm 1:1 playback;
- bit-perfect status can be false-positive;
- meters are treated as physical proof;
- DVS visibility is treated as Dante route proof;
- Dante route proof is treated as speaker proof;
- dependency/license status is unknown for a runtime dependency;
- test evidence cannot distinguish local software proof from hardware proof.
