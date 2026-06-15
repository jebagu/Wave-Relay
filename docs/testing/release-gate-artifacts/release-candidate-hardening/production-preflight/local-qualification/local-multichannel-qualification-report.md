# Wave Relay Local Multichannel Qualification Report

Generated: 2026-06-15T20:14:34Z

## Automated Evidence

- Full headless/unit suite: pass.
- Fixture verification: pass.
- Realtime guardrail: pass.
- Headless mono monitor proof: pass through `PlaybackEngineHeadlessAcceptanceTest`.
- Headless 32-channel 1:1 identity proof: pass through `PlaybackEngineOneToOneTest`.
- Headless 33-channel ignore proof: pass through `PlaybackEngineOneToOneTest`.
- Headless inactive-output silence proof: pass through `PlaybackEngineOneToOneTest`.
- User workflow smoke: pass. User workflow smoke artifact present at /Users/jeremyguillory/Documents/vibecode-projects/Wave Relay JUCE/docs/testing/user-workflow-smoke.md.
- Local monitor human proof: human-reported-incomplete. Incomplete local monitor human proof artifact present at /Users/jeremyguillory/Documents/vibecode-projects/Wave Relay JUCE/docs/testing/local-monitor-proof.md.

## Device Availability Notes

- Core Audio device snapshot captured at /Users/jeremyguillory/Documents/vibecode-projects/Wave Relay JUCE/docs/testing/release-gate-artifacts/release-candidate-hardening/production-preflight/local-qualification/coreaudio-device-snapshot.txt.
- BlackHole unavailable: no Core Audio device name containing BlackHole was found.
- DVS unavailable: no Core Audio device name containing Dante Virtual Soundcard or DVS was found.

## Qualification Labels

- Local-ready: not-claimed by this automated run; local monitor human evidence status is `human-reported-incomplete`.
- Virtual-device-proven: not claimed by this automated run; BlackHole 32/64 or equivalent virtual-device capture must prove CH001-CH032 identity and inactive-channel silence.
- Dante routing: not claimed by this automated run.
- Speaker proof: not claimed by this automated run.

## Required External Evidence Before Stronger Claims

- Local-ready release labeling requires a dated human mono-monitor note naming the output device, app build, source file, output mode, expected audible result, and observed result.
- Virtual-device-proven requires a virtual-device capture artifact, channel identity matrix, inactive-channel silence stats, device identity, sample rate, buffer size, and tolerance.
- Dante-ready requires DVS plus Dante Controller routing evidence and remains outside this local qualification script.
- Speaker-proven requires physical speaker or trusted on-site capture evidence and remains outside this local qualification script.
