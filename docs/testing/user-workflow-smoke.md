# Wave Relay User Workflow Smoke

Date: 2026-06-15

Scope: Milestone U9, Gate 13 UI composition, source-open workflow, transport workflow, warning visibility, metadata visibility, and UI/audio-boundary evidence.

## Current Human Smoke Result

Observed app build:

- `v0.1.0 build debug-20260615191943 (Debug)`

Observed source:

- `human-test-files/01-single-wav/with-json-sidecar/stereo_amplitude_48k_16bit.wav`

Observed result:

- Source preparation completed.
- The source validated as a single WAV-family source.
- JSON sidecar metadata populated the title, artist, and album display.
- Album-art placeholder was shown.
- The transport reached `Ended` after playback.
- `Bit-perfect: yes` stayed visible for the 48 kHz source on the 48 kHz device.
- The insufficient-visible-output warning stayed visible while using the stereo Studio Display output.
- The fixed source/file meter row and Mono Monitor Out meter remained visible in the left transport rail.

This confirms the JSON-sidecar single-WAV workflow is usable through the current GUI for source open, metadata display, play-to-end, warning visibility, and status display.

## Repeatable Manual Smoke

Use a fresh Debug app launch and the files under `human-test-files`.

1. Open `01-single-wav/with-json-sidecar/stereo_amplitude_48k_16bit.wav`.
2. Confirm preparation completes, the source path is visible, metadata appears as `Current Wave Relay Fixture`, `Sonic Sphere`, and `Wave Relay Test Album`, and the placeholder artwork appears.
3. Press Play. Confirm the transport enters playback and then reaches `Ended` for this short fixture.
4. Confirm the source/file meter row shows CH001-CH030 plus LFE and that Mono Monitor Out remains visible.
5. Confirm the insufficient-visible-output warning remains visible on a stereo output device.
6. Switch output mode between `1:1 discrete` and `Mono downmix`; confirm the state label changes and no crash occurs.
7. Open `01-single-wav/no-sidecar/stereo_amplitude_48k_16bit.wav`; confirm fallback metadata appears and preparation completes.
8. Open `01-single-wav/invalid-sidecar/stereo_amplitude_48k_16bit.wav`; confirm audio validation remains valid, metadata reports a sidecar problem clearly, and playback is not blocked only because sidecar metadata is invalid.
9. Open `02-multi-mono/valid-32-channel-folder`; confirm the folder validates as a 32-channel source, routes only the first 31 channels in 1:1 mode, and keeps the stereo-output warning visible.
10. Open an invalid folder under `03-invalid-sources`; confirm the UI reports an invalid source and Play stays disabled or rejected.
11. Use seek, Pause, Stop, and Play again on a valid source; confirm position/status update without a crash.
12. Use report copy/export if enabled in the build; confirm the report uses visible source/device/status facts and does not claim Dante routing or speaker proof.

## Automated Coverage

- `PlaybackWorkflowStateMachineTest` covers no-source rejection, unsupported source rejection, mismatched multi-mono rejection, source replacement, Play, Pause, Stop, seek, replay from ended, output-mode change, device-policy repair, partial 1:1 output, mono monitor output, and SRC-unavailable blocking.
- `PlaybackStatusModelTest` covers graph policy labels, warning facts, bit-perfect/SRC policy, and proof-label policy.
- `PlaybackPreparationTest` covers decoded-memory preparation and invalid source preparation.
- `MetadataSidecarTest` covers sidecar metadata, invalid sidecar behavior, missing artwork, unknown fields, and fallback behavior.
- `ValidationReportTest` covers non-realtime report fields for source, sidecar, device, proof, warnings, and status.
- `MeterDisplayModelTest` covers always-visible fixed source-meter and Mono Monitor Out display text from snapshots.

## Boundary Audit

- UI open, validation, metadata sidecar parsing, report formatting, and album-art path handling remain outside the audio callback.
- The callback receives only prepared source state and bounded render requests through existing `PlaybackEngine` paths.
- No GUI work, file I/O, sidecar parser work, report generation, image decode, device enumeration, logging, locks, or allocation is introduced into the callback by this smoke milestone.
- This smoke result does not claim `Local-ready`, `Virtual-device-proven`, `Dante-visible`, `Dante-routed`, or `Speaker-proven` evidence.

## Remaining Manual Proof

- Device switch smoke still needs a human pass on the target machine's actual output-device menu.
- Report copy/export still needs a human pass if the current app build exposes the control.
- Local monitor, virtual-device capture, Dante routing, and Sonic Sphere physical output remain U10 and later proof lanes.
