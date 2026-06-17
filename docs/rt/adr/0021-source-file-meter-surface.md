# ADR 0021: Source File Meter Surface

Status: accepted

Date: 2026-06-16

## Context

Wave Relay needs the primary meter row to answer whether each decoded FEY-style source file/channel is alive, even when the current Core Audio output exposes fewer channels. The product surface is now 31 source channels: CH001-CH030 full-range plus LFE at source channel 31 / CH031. The previous program meter scanned physical output channels after routing, so a 30- or 31-file source on stereo hardware could only show the routed hardware outputs moving.

The change is callback-reachable through `PlaybackEngine::renderOneToOne`, so it must remain bounded and must not add decoding, file I/O, UI calls, logging, allocation, locks, SRC, telemetry, or proof-lane escalation in the audio callback.

Searches performed:

- Existing project: `PlaybackEngine`, `sourceScratch`, `MeterHandoff`, `MeterDisplayModel`, `MeterStripComponent`, `audio_surface_registry`, `thread_map`.
- JUCE: `AudioBuffer`, `MemoryAudioSource`, `dsp::BallisticsFilter`, `Decibels`, `Timer`, `Component::paint`.
- Realtime index terms: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `latest value`, `SPSC`, `seqlock`, `RMS`, `VU`, `PPM`, `LUFS`, `true peak`, `BallisticsFilter`, `AudioBuffer`, `Decibels`.

## Decision

Use the existing prepared-source scratch buffer as the source of truth for the primary visible meter row:

- Tap `sourceScratch` immediately after the prepared source pull and before output routing, gain, mono fold-down, and output proof policy.
- Use prepared `juce::dsp::BallisticsFilter<float>` instances in RMS mode for the visible source activity bars.
- Publish source/file peaks and clip counts from `sourceScratch`.
- Publish source/file RMS and has-signal scalars from `sourceScratch`.
- Always show 31 source meter slots: CH001-CH030 plus LFE.
- Keep `Mono Monitor Out` as a separate source-sum RMS/peak meter over all readable source channels.
- Publish zero RMS/peak/clip values for missing source channels, including missing LFE.
- Publish silence while still reporting the fixed 31 source slots for stopped, no-source, and oversized-block paths.
- If output capacity is insufficient after the source pull, keep device outputs cleared but preserve the source meter snapshot; the source read position is restored so blocked output does not silently consume transport progress.
- Keep all display labels, dB formatting, and painting on the UI thread.

Physical output availability remains playback/status truth only. It does not suppress source/file meter movement once the prepared source is pulled.

## Rejected Options

- Continue using physical output buffers for the primary row: this hides source channels on stereo or partial-output hardware.
- Add custom VU, PPM, LUFS, BS.1770, true peak, or dBTP: out of scope and semantically different from source activity bars.
- Add SPSC, seqlock, telemetry transport, or a new metering dependency: unnecessary for fixed latest display values.
- Claim source meter movement as hardware, Dante, or speaker proof: rejected by the proof-lane contract.

## Consequences

- Source/file meters show decoded RMS activity before hardware proof and before physical-output capacity limits.
- Peak/clip values remain available for diagnostics and later peak marker UI.
- `Mono Monitor Out` can still reflect channels above the visible 31-source surface.
- Missing LFE remains a visible silent placeholder until future explicit LFE/subwoofer generation exists.
- The callback does bounded sample scans, prepared JUCE RMS ballistics, source-position restore on insufficient-output meter taps, and atomic stores only.
- Existing output status and proof labels remain responsible for explaining partial 1:1, device width, Dante visibility, and physical speaker proof.

## Verification

- `scripts/run_tests.sh`
- `scripts/check_rt_audio.sh`
- `scripts/check_playback_state_graph_contract.py`
- Debug and Release builds
