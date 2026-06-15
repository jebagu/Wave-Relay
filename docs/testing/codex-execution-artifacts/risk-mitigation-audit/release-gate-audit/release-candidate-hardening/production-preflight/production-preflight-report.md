# Wave Relay Dante/Sonic Sphere Production Preflight

Generated: 2026-06-15T07:32:24Z

## Automated Preflight

- Local qualification: pass. See `/Users/jeremyguillory/Documents/vibecode-projects/Wave Relay JUCE/docs/testing/codex-execution-artifacts/risk-mitigation-audit/release-gate-audit/release-candidate-hardening/production-preflight/local-qualification/local-multichannel-qualification-report.md`.
- Debug build: pass.
- Release build: pass.
- Realtime guardrail: pass through local qualification.
- Fixture verification: pass through local qualification.
- Core Audio production device snapshot captured at /Users/jeremyguillory/Documents/vibecode-projects/Wave Relay JUCE/docs/testing/codex-execution-artifacts/risk-mitigation-audit/release-gate-audit/release-candidate-hardening/production-preflight/coreaudio-production-device-snapshot.txt.
- DVS unavailable: no Core Audio device name containing Dante Virtual Soundcard or DVS was found.

## Manual Evidence Still Required

- Wired gigabit Dante network confirmation.
- DVS or Dante/Core Audio device selected and configured for at least 32 outputs.
- Dante Controller sample-rate and clock-domain confirmation.
- Dante Controller route/subscription export for channels 1 through 32.
- Wave Relay device output-count confirmation.
- 32-channel channel walk through the intended route.
- Per-channel identity confirmation by physical speaker observation or trusted capture.
- 30-minute soak at intended production buffer size.

## Claims From This Preflight

- Dante-ready: not claimed.
- Speaker-proven: not claimed.
- Dante-routed: not claimed.
- Physical Sonic Sphere proof: not claimed.

This preflight is not a substitute for Dante Controller route export, channel identity proof, or physical/capture evidence.
