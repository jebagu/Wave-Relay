# Real-Time Thread Map

This project separates UI, audio, and background ownership. Keep thread boundaries explicit in every audio-related change.

Current state: this checkout contains a Projucer-owned JUCE app, generated Xcode project files, planning docs, setup guardrails, a local multichannel qualification runner, a production preflight/manual evidence gate, a release-candidate hardening runner, a basic release-gate audit runner, a risk-and-mitigation audit runner, a Codex execution-rules audit runner, a JUCE audio callback host, a silence-capable realtime kernel, bounded 1:1 and mono monitor playback modes for already-prepared sources, callback-reachable JUCE-smoothed master gain, callback-published atomic playback progress/status, a UI-owned master-volume target control, an explicit UI-owned output-mode selector, UI-side output-device selector, UI-side playback graph policy, UI-side bit-perfect/SRC/blocked-output status modeling, background-prepared read-only metadata sidecar discovery with UI display, UI-only warning aggregation, UI-side CSV validation report snapshot formatting, a callback-reachable bounded latest-value source/file meter handoff, a timer-polled always-visible graphical Source CH001-CH030 plus LFE plus Mono Monitor Out meter row, a UI-owned Core Audio output status display, a single-window JUCE utility composition with source-open and transport controls, a bounded internal 32-channel channel-walk test-signal foundation, a JUCE-reader source validation layer with flexible deterministic `CH###` token folder matching, a request-id background preparation path, a value-type prepared playback state model, a U3/U4 source-handoff path that approves only decoded `juce::MemoryAudioSource` callback pulls with quiesced handoff, and an offline deterministic fixture generator. Runtime user-file sources can be installed stopped and controlled with Play, Pause, Stop, visible progress, drag-to-seek, quiesced seek/reset, explicit `1:1 discrete` or `Mono downmix` output modes, and UI-side output-device selection; no telemetry transport, image decode path, metadata-driven routing, or callback-reachable file-backed source implementation exists yet.

## UI Thread

The UI thread owns:

- JUCE `Component` instances.
- Sliders, buttons, menus, labels, and other controls.
- Painting and layout.
- File choosers and user interaction.
- Display-only state derived from audio or background work.

UI objects must not be called from the audio thread.

Current implementation status:

- `Source/Main.cpp` owns the JUCE application and main window.
- `Source/WaveRelayAudioComponent.*` owns the visible placeholder component and configures JUCE audio startup on the UI side.
- `Source/WaveRelayAudioComponent.*` also collects device facts through JUCE `AudioDeviceManager`/`AudioIODevice` on startup and when the device manager changes.
- `Source/WaveRelayAudioComponent.*` owns the output-device selector. Output-device changes run through `AudioDeviceManager::setAudioDeviceSetup` on the UI thread, stop playback intent while switching, quiesce the callback when a runtime source is connected, update active-output facts, re-evaluate graph policy, and resume playback only when the previous state was Playing and the new device is unblocked.
- `Source/ui/DeviceStatusModel.*` formats current output-channel facts plus DVS/BlackHole name hints for UI display.
- `Source/ui/SourceValidation.*` can validate selected WAV-family files and deterministic multi-mono folders whose WAV-family filename stems contain exactly one unambiguous `CH###` token, and format selected-source display state.
- `Source/ui/PlaybackPreparation.*` can convert valid source facts into prepared playback value-state outside the audio callback, decode selected sources into memory on the background path, discover read-only sidecar metadata for the selected source, own request-id preparation snapshots for preparing/completed/failed/cancelled/stale state, and record the accepted decoded-memory source handoff.
- `Source/ui/MeterDisplayModel.*` formats compact meter summaries and graphical row labels outside the audio callback.
- `Source/ui/MeterDisplayModel.*` also owns the display polling cadence contract for meter UI updates.
- `Source/ui/MeterOutputSettings.*` owns persisted meter-output settings for local meter and Orbisonic telemetry source selection.
- `Source/ui/OrbisonicSourceLaneTelemetry.*` maps timer-polled source/file meter snapshots into Orbisonic `sourceLaneMeters` frames and owns registry/shared-memory publication outside the audio callback.
- `Source/ui/PlaybackStatusModel.*` computes playback graph policy, bit-perfect, SRC, monitor-mode, volume status, and warning strings outside the audio callback.
- `Source/ui/MetadataSidecar.*` parses JSON/XML/YAML sidecars for read-only display outside the audio callback; app source-open workflow calls it from the background preparation lane and UI code formats only the published result.
- `Source/ui/ValidationReport.*` formats non-realtime source/device/playback/metadata snapshots into CSV diagnostics with proof-lane labels.
- `Source/WaveRelayAudioComponent.*` uses a JUCE `Timer` to poll `PlaybackEngine::readMeterSnapshot` at display cadence and update the always-visible graphical meter row and compact meter summary on the UI thread.
- `Source/WaveRelayAudioComponent.*` owns the master-volume slider and writes only an atomic master-gain target into `PlaybackEngine`.
- `Source/WaveRelayAudioComponent.*` owns the output-mode selector. Mode changes consult UI-side graph policy, quiesce before applying `PlaybackEngine::setOutputModeOutsideCallback`, and keep mono mode displayed as monitor-only and not bit-perfect.
- `Source/WaveRelayAudioComponent.*` owns Play/Pause/Stop buttons, seek-progress readout, and a drag-to-seek slider for the decoded-memory runtime source. Play first consults UI-side graph policy; blocked no-device, insufficient-output, and SRC-unavailable states do not start playback. Stop and Seek detach the audio callback before mutating the source read position.
- `Source/WaveRelayAudioComponent.*` displays the current read-only metadata/sidecar status published by the background preparation snapshot and owns async UI file/folder chooser commands for display-only source selection.
- `Source/WaveRelayAudioComponent.*` starts background source preparation after a file/folder selection, displays the immediate preparing snapshot, and applies only current request completions on the message thread.
- `Source/WaveRelayAudioComponent.*` composes source, output, playback, metadata, warning, report, and meter panels on the UI thread only.
- `Source/WaveRelayAudioComponent.*` owns a UI-only command that copies the current validation report CSV to the clipboard.
- `Source/WaveRelayAudioComponent.*` installs decoded `juce::MemoryAudioSource` instances by detaching the audio callback, clearing the old source, setting the prepared source, leaving playback stopped, and reattaching the callback.
- Active output counts and output mode are configured outside the audio callback. The UI quiesces before active-output updates, output-mode changes, source pointer replacement, source destruction, reset, or seek mutation.
- No UI-to-audio control handoff beyond source install, output-mode selection, output-device selection, meter-output settings, telemetry publication, and transport controls exists yet.

## Audio Thread

The audio thread owns only:

- The audio callback.
- Callback-reachable realtime kernel or processor state.
- Preallocated DSP state.
- Simple atomics.
- Audio buffers passed into the callback.

The audio callback must stay thin and delegate realtime work to the registered realtime surface.

The audio thread must never call:

- UI code.
- File I/O.
- Logging.
- Locks or mutexes.
- Networking.
- JSON or XML parsing.
- Filesystem access.
- Blocking waits or condition variables.
- Heap allocation.

Current implementation status:

- `Source/WaveRelayAudioComponent.cpp` implements `prepareToPlay`, `getNextAudioBlock`, and `releaseResources`.
- `getNextAudioBlock` is thin and delegates to `wave_relay::rt::PlaybackEngine::renderOneToOne`.
- `Source/rt/AudioKernel.*` owns the silence-only realtime kernel.
- `Source/rt/PlaybackEngine.*` owns callback-reachable 1:1 playback routing and mono monitor playback for already-prepared `juce::PositionableAudioSource` instances.
- `Source/rt/MeterHandoff.*` owns callback-reachable fixed meter atomics, prepared JUCE RMS ballistics, and bounded sample scans for CH001-CH030 plus LFE source/file RMS/peaks, Mono Monitor Out RMS/peak, clip counts, and non-finite counts.
- `Source/rt/InternalTestSignal.*` owns the callback-safe internal channel-walk test generator, but the app does not enable it by default.
- `AudioKernel::renderChannelWalkTestSignal` is covered by offline tests and must remain development/test infrastructure until a later milestone adds explicit runtime gating.
- `PlaybackEngine` clears outputs first, taps the prepared source for source-meter truth before output routing, blocks oversized callback blocks instead of resizing, and pulls only from an already-prepared source. UI-side graph policy is responsible for preventing known blocked playback starts before callback rendering.
- In 1:1 mode, `PlaybackEngine` copies at most the first 32 finite source channels to matching output channels 1 through 32.
- In mono monitor mode, `PlaybackEngine` sums all finite readable prepared-source scratch channels, including channels above CH031, into output channel 1 only. It does not output stereo, normalize, or apply bass management.
- Output-mode selection is not changed from the audio thread. The audio callback only follows the current mode branch already set outside the callback.
- `PlaybackEngine` reads an atomic master-gain target and advances a JUCE `SmoothedValue` in the callback before publishing meter stats.
- `PlaybackEngine` reads atomic play intent and publishes callback status through an atomic status slot; structural prepared-source state remains outside-callback owned.
- `PlaybackEngine` publishes current read position, source length, and `ended` status through fixed atomics. UI formatting and slider mutation read those atomics outside the callback.
- `PlaybackEngine` publishes silence to the meter handoff for stopped, missing-source, and oversized-block paths.
- `PlaybackEngine` publishes latest source RMS/peak meter stats immediately after pulling the prepared source block, before output routing/gain/mono policy. The source/file meters always expose 31 visible slots, scanning readable prepared-source scratch channels CH001-CH030 plus LFE when present and publishing silence for missing source slots; Mono Monitor Out scans all readable prepared-source scratch channels. Insufficient-output paths can therefore show source activity while device outputs remain cleared.
- Device status collection is not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Meter UI formatting, graphical meter painting, and label updates are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Orbisonic telemetry registry writes, shared-memory mapping, shared-memory frame publication, and settings persistence are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Playback status computation and string formatting are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Warning aggregation and panel layout are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Validation report snapshot formatting, CSV escaping, and clipboard export are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Local qualification report generation, Core Audio device snapshot collection, and proof-label reporting are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Production preflight, Dante Controller route export, physical/capture evidence collection, and soak reporting are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Release-candidate hardening report generation, timing summaries, memory observations, and release-label summaries are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Metadata sidecar discovery, parsing, album-art path checks, channel-label formatting, and warning formatting are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- File chooser launch/result handling and selected-source display formatting are not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Source validation is not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Playback preparation is not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- Background preparation completion handling is not called from `prepareToPlay`, `getNextAudioBlock`, or `releaseResources`.
- No `AudioFormatReaderSource`, `AudioTransportSource`, `BufferingAudioSource`, or `TimeSliceThread` instance is callback-reachable, and those file-backed/direct transport chains are rejected for callback pulls in this release path.
- The only U3/U4-approved user-source callback shape is a fully decoded `juce::MemoryAudioSource` whose source replacement, destruction, reset, and seek changes occur while the callback is quiesced.
- Runtime product playback installs stopped decoded sources only, then transport controls can request Play/Pause and quiesced Stop/Seek. Progress display follows callback-published atomics, drag-to-seek commits through the quiesced seek path, and output-mode UI can select `1:1 discrete` or `Mono downmix`; mono is local monitor only and not bit-perfect.

## Background Work

Background work owns:

- File I/O.
- Decoding.
- Waveform analysis.
- Scanning.
- Metadata.
- Any slow, blocking, or unpredictable work.

Background workers may prepare immutable or preallocated data for the audio thread, but handoff must be non-blocking and must not require the audio thread to allocate, lock, parse, or wait.

Current implementation status:

- `Source/ui/PlaybackPreparation.*` owns a request-id background preparation coordinator for user-selected single files and multi-mono folders.
- Device status currently runs on the UI side, not a background worker.
- Source validation can still run synchronously in tests, but the app source-open workflow starts background preparation and posts only current completions back to the message thread. Flexible `CH###` filename token parsing remains background/UI-side only.
- Broad multi-mono folder validation runs on the background preparation path, not the message thread.
- Source replacement/cancel behavior is request-id based: a newer selection invalidates older completions, and stale worker results are ignored before UI publication.
- Metadata sidecar parsing can still run synchronously in tests, but the app source-open workflow discovers/parses the selected source sidecar on the background preparation path.
- Metadata sidecar discovery and album-art path checks are on the background/preparation lane for selected sources; future image decode remains assigned to that lane before it becomes broad user-facing work.
- Playback preparation currently models immutable source facts, request-id lifecycle state, progress status, and the U3/U4-audited decoded-memory handoff choices.
- `PlaybackEngine` source configuration, active output count updates, progress readout formatting, and seek are outside-callback operations. Play/Pause are outside-callback atomic intent updates; Stop+reset and Seek quiesce the callback before source read-position mutation.
- `PlaybackEngine` output mode, master-gain target changes, scratch resizing for prepared sources, including above-31-channel mono-meter and mono-monitor visibility, happens outside the callback.
- Actual reader creation, full decode into `juce::AudioBuffer<float>`, `juce::MemoryAudioSource` construction, source lifetime ownership, and quiesced handoff remain outside the callback before a stopped user-file source is installed.
- Metadata sidecars are display-only and must not mutate prepared source channel counts, output mode, routing, transport state, or device configuration.
- Validation reports are display/export artifacts only. They must not request callback synchronization, mutate playback state, or claim Dante routing or speaker proof without later hardware evidence.
- `scripts/run_local_qualification.sh` is an offline qualification runner. It may execute tests, guardrails, fixture verification, and device snapshot commands outside the app process, but it must not be represented as callback code, Dante routing proof, or physical speaker proof.
- `scripts/run_production_preflight.sh` is an offline production preflight runner. It may execute local qualification and app builds outside the app process, but it does not automate Dante Controller, perform physical/capture proof, or claim `Dante-ready`/`Speaker-proven`.
- `scripts/run_release_candidate_hardening.sh` is an offline hardening runner. It may execute production preflight and write release-candidate artifacts outside the app process, but it does not assign a public release label.
- `scripts/run_release_gate_audit.sh` is an offline basic release-gate auditor. It may execute release-candidate hardening and write a gate matrix outside the app process, but it does not add playback behavior, device selection, capture proof, or a public release label.
- `scripts/run_risk_mitigation_audit.sh` is an offline risk-control auditor. It may execute the basic release-gate audit and write a risk matrix outside the app process, but it does not add runtime behavior, weaken proof lanes, or assign a public release label.
- `scripts/run_codex_execution_rules_audit.sh` is an offline execution-rules auditor. It may execute the risk-and-mitigation audit and write a rule matrix outside the app process, but it does not add runtime behavior, advance future milestones, or assign a public release label.
- `tests/rt/PlaybackEngineHardeningTest.cpp` exercises existing callback-reachable `PlaybackEngine` behavior in a test process using preallocated buffers; it does not add runtime instrumentation to the app callback.
- The human production session owns Dante Controller route export, wired-network confirmation, physical/capture channel identity evidence, and soak evidence.
- `scripts/generate_test_fixtures.sh` and `scripts/generate_test_fixtures.py` generate WAV/sidecar fixtures offline for tests only.
- Generated fixture binaries live under ignored `tests/fixtures/generated/`; manifest docs live under `docs/fixtures/`.
