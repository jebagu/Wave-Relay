# Dante/Sonic Sphere Production Gate

This gate is the first place a Wave Relay run may claim `Dante-ready` or `Speaker-proven`.

Local tests, app meters, Core Audio device visibility, DVS visibility, and virtual-device capture are useful evidence, but none of them alone prove physical Sonic Sphere output.

## Preflight

Run before any on-site Dante/Sonic Sphere session:

```sh
scripts/run_production_preflight.sh
```

Default artifacts:

- `docs/testing/production-gate-artifacts/production-preflight-report.md`
- `docs/testing/production-gate-artifacts/production-preflight-summary.csv`
- `docs/testing/production-gate-artifacts/production-result-template.md`
- `docs/testing/production-gate-artifacts/coreaudio-production-device-snapshot.txt`
- `docs/testing/production-gate-artifacts/local-qualification/`

The preflight runs local qualification, Debug build, Release build, fixture verification, and the realtime guardrail. It still does not claim Dante routing or speaker proof.

## Required Evidence For `Dante-ready`

- Wired gigabit Dante network is used; Wi-Fi is not in the Dante audio path.
- DVS or another Dante/Core Audio device is running before Wave Relay starts.
- The selected output device exposes at least 32 output channels.
- DVS and receiver use the intended production sample rate, normally 48 kHz.
- Dante Controller shows DVS and the intended receiver in the same clock domain.
- Dante Controller route/subscription export maps transmit channels 1 through 32 to the intended receive channels.
- Wave Relay sees the selected output device and reports the expected output count.
- A 32-channel channel walk is played through the intended route.

`Dante-ready` does not mean physical speaker identity is proven.

## Required Evidence For `Speaker-proven`

- Every channel identity is confirmed by physical speaker observation or trusted on-site capture.
- CH001 through CH030 reach the intended full-range outputs.
- CH031 reaches LFE 1.
- CH032 reaches LFE 2, or the target-system exception is explicitly documented.
- Inactive channels are silent within the accepted tolerance.
- A 30-minute soak passes at the intended production buffer size.
- No dropouts, clock warnings, route warnings, unexpected mutes, or memory-growth trend are observed during soak.

## Stop Conditions

Stop and do not claim `Dante-ready` or `Speaker-proven` if any of these occur:

- Wi-Fi is in the Dante audio path.
- DVS was not running before Wave Relay started.
- DVS is not visible to macOS/Core Audio.
- Wave Relay does not show the selected DVS/Dante/Core Audio device with enough outputs.
- Dante Controller does not show the intended receiver.
- DVS and receiver are not in the same clock domain.
- DVS/receiver sample rates do not match the intended production rate.
- Any route/subscription for CH001 through CH032 is missing or unhealthy.
- Any channel identity is missing, swapped, or ambiguous.
- Physical/capture proof is missing.
- The 30-minute soak fails.
- Build, test, fixture, or realtime guardrail preflight fails.

## Result Template

Use the generated `production-result-template.md` during the manual session. The final result must choose exactly one release label:

- `Local-ready`
- `Multichannel-ready`
- `Dante-ready`
- `Speaker-proven`

The label must match the evidence actually attached. Do not promote a result because the next stronger gate was partially observed.
