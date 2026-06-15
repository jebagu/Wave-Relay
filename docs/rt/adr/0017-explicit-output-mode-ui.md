# ADR 0017: Explicit Output Mode UI

Date: 2026-06-15

## Status

Superseded by ADR 0020 for `1:1 discrete` partial-output playback.

## Context

Runtime user-file playback can now install a decoded `juce::MemoryAudioSource` and control Play, Pause, Stop, and Seek. This ADR originally treated the default 1:1 discrete output path as blocked when the current Core Audio device had fewer active output channels than the routed source width. ADR 0020 supersedes that behavior with partial 1:1 playback on matching active outputs.

The app already has a tested mono monitor path in `PlaybackEngine`. That path is intentionally not bit-perfect: it sums finite readable source channels to output channel 1 only, does not produce stereo, does not normalize, and is not physical speaker proof.

## Decision

Add an explicit output-mode selector to the Playback Truth panel:

- `1:1 discrete`
- `Mono downmix`

The default remains `1:1 discrete` so the app does not silently alter production-routing semantics. The UI status model now treats insufficient active outputs as a blocked, not-bit-perfect playback state and points the user to Mono downmix for local audible monitoring.

Mode changes use the existing `PlaybackEngine::setOutputModeOutsideCallback` path. No new player, transport, decoder, SRC, ring buffer, device backend, or DSP dependency is introduced.

## Reuse Decision

- Existing project pattern: reuse `PlaybackEngine` output mode state, existing mono downmix render tests, and UI-side `PlaybackStatusModel`.
- JUCE classes/patterns: existing JUCE `AudioSource` callback lifecycle, `juce::MemoryAudioSource`, `juce::AudioBuffer`, `juce::TextButton` radio-style controls.
- Local index searches: `Decision: use`, `Decision: study`, `Decision: manual-review`, `Decision: avoid`, `PlaybackOutputMode`, `mono downmix`, `AudioTransportSource`, `MemoryAudioSource`, `SmoothedValue`, `AudioBuffer`, `SRC`, `stereo downmix`, `bit-perfect`.
- License: existing JUCE dependency only.
- Real-time safety: output-mode writes happen outside the callback. The callback only reads already-owned mode state and executes the existing bounded 1:1 or mono render branch.
- Prepared outside callback: source decode, memory-source construction, output-mode selection, active-output facts, status formatting, and UI warnings.
- Forbidden inside callback: UI calls, string formatting, source replacement, source seek/reset, file I/O, SRC, hidden normalization, stereo downmix, device reconfiguration, locks, allocation, logging, parser work, networking, and blocking waits.

## Consequences

- Users with stereo output can select Mono downmix to hear a local monitor signal from multichannel material.
- Mono downmix is visibly marked as not bit-perfect and monitor-only.
- 1:1 discrete remains the default and remains blocked when active output capacity is insufficient.
- 32-channel program meters and mono downmix meter remain visible in both modes.
