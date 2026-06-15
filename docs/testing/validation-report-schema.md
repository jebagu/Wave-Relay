# Wave Relay Validation Report Schema

Schema version: `wave-relay-validation-report-v1`

CSV headers:

```csv
schema_version,snapshot_source,source_path,source_type,source_valid,source_channels,routed_one_to_one_channels,ignored_one_to_one_channels,mono_downmix_input_channels,sample_rate,bits_per_sample,sample_frames,duration_seconds,sidecar_status,device_status,output_device_name,visible_output_channels,active_output_channels,src_status,bit_perfect_status,proof_lanes,warnings
```

Rules:

- `snapshot_source` must be `non-realtime snapshot`.
- `proof_lanes` uses `|` between labels from `docs/testing/wave-relay-objective-audio-test-gate-plan.md`.
- Local device visibility may use `Device-visible` or `Dante-visible`, but it must not imply `Speaker-proven`.
- `warnings` must include a hardware-proof warning unless a later gate has explicit Dante route and speaker/capture evidence.
- CSV values use standard quote escaping for commas, quotes, and newlines.
