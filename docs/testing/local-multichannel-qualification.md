# Local Multichannel Qualification

This gate separates headless/local readiness from Dante routing and physical speaker proof.

## Runner

Use:

```sh
scripts/run_local_qualification.sh
```

Default artifacts:

- `docs/testing/local-qualification-artifacts/local-multichannel-qualification-report.md`
- `docs/testing/local-qualification-artifacts/local-multichannel-qualification-summary.csv`
- `docs/testing/local-qualification-artifacts/coreaudio-device-snapshot.txt`

The runner executes the full headless/unit suite, fixture verification, and realtime guardrail. It also records a Core Audio device snapshot when `system_profiler` is available.
When `docs/testing/user-workflow-smoke.md` exists, the runner records that the current user workflow smoke artifact is present. It does not treat that artifact as device/capture proof.
When `docs/testing/local-monitor-proof.md` exists, the runner records that local monitor human evidence is present. That is still tracked separately from virtual-device capture, Dante route proof, and speaker proof.
Use `scripts/record_local_monitor_proof.sh` to write a complete local monitor artifact with output device, app build, source file, output mode, expected result, observed result, and current Git revision.

## Current Proof Lanes

- `Headless-buffer-proven`: existing tests render into memory buffers and prove mono monitor, 32-channel 1:1 identity, 33-channel ignore behavior, inactive-channel silence, insufficient-output blocking, and meter publication.
- `User-workflow-smoke-proven`: the app workflow can open, validate, prepare, display warnings/metadata, and play through the current GUI with human observation recorded in `docs/testing/user-workflow-smoke.md`.
- `Local-monitor-human-reported`: a human reported the prompted mono monitor workflow passed, recorded in `docs/testing/local-monitor-proof.md`. The runner reports `human-reported-complete` only when that artifact has `Release evidence status: complete`.
- `Device-visible`: a Core Audio device name/count appears in a non-realtime device snapshot.
- `Virtual-device-capture-proven`: reserved for a future BlackHole 32/64 or equivalent capture artifact.

The current runner does not produce `Virtual-device-capture-proven` because no BlackHole 32/64 or equivalent capture artifact is attached. If BlackHole is visible, the report records that capture evidence is still required before claiming virtual-device proof.

## Label Rules

- `Local-ready` release labeling requires a dated built-in or headphone mono-monitor human test note naming the output device, app build, source file, output mode, expected audible result, and observed result. The runner may report `evidence-complete` for the local-ready column only when the local monitor artifact is complete; it still does not create virtual, Dante, or speaker proof.
- `Virtual-device-proven` requires BlackHole 32/64 or equivalent virtual-device capture proving CH001-CH032 identity and inactive-channel silence.
- `Multichannel-ready` may only be assigned from virtual-device or physical/capture evidence that proves the intended 32-channel identity and inactive-channel silence.
- `Dante-ready` is not produced by this gate.
- `Speaker-proven` is not produced by this gate.

## Manual Checklist

Record these facts when doing local human verification:

- Date, app build, and Git revision.
- Output device name, device type, sample rate, and buffer size.
- Whether built-in output or headphones played the mono monitor path.
- Whether BlackHole 32/64 or equivalent virtual device was installed and selected.
- Capture file path, channel count, sample rate, duration, and stats tool output if virtual-device capture is performed.
- Channel identity matrix for CH001-CH032.
- Inactive-channel silence stats and tolerance.
- Explicit note that no Dante route or physical speaker proof is claimed by local capture.

## CSV Schema

`local-multichannel-qualification-summary.csv` uses schema version `wave-relay-local-qualification-v3` with these stable columns:

```text
schema_version,generated_utc,headless_unit_suite,fixture_verify,realtime_guardrail,user_workflow_smoke,local_monitor_human_proof,mono_monitor_headless,one_to_one_32_identity,source_33_ignore,inactive_channel_silence,blackhole_status,dvs_status,local_ready,virtual_device_proven,dante_routing_claim,speaker_proof_claim
```

Allowed readiness values are `pass`, `fail`, `not-claimed`, or a plain English availability note for device status columns.
