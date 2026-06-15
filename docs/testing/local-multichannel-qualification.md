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

## Current Proof Lanes

- `Headless-buffer-proven`: existing tests render into memory buffers and prove mono monitor, 32-channel 1:1 identity, 33-channel ignore behavior, inactive-channel silence, insufficient-output blocking, and meter publication.
- `Device-visible`: a Core Audio device name/count appears in a non-realtime device snapshot.
- `Virtual-device-capture-proven`: reserved for a future BlackHole 32/64 or equivalent capture artifact.

The current runner does not produce `Virtual-device-capture-proven` because the app does not yet expose user-file playback, device selection, or a capture hook. If BlackHole is visible, the report records that capture evidence is still required before claiming `Multichannel-ready`.

## Label Rules

- `Local-ready` requires a dated built-in or headphone mono-monitor human test note.
- `Multichannel-ready` requires BlackHole 32/64 or equivalent virtual-device capture proving CH001-CH032 identity and inactive-channel silence.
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

`local-multichannel-qualification-summary.csv` uses schema version `wave-relay-local-qualification-v1` with these stable columns:

```text
schema_version,generated_utc,headless_unit_suite,fixture_verify,realtime_guardrail,mono_monitor_headless,one_to_one_32_identity,source_33_ignore,inactive_channel_silence,blackhole_status,dvs_status,local_ready,multichannel_ready,dante_routing_claim,speaker_proof_claim
```

Allowed readiness values are `pass`, `fail`, `not-claimed`, or a plain English availability note for device status columns.
