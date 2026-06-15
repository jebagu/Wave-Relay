# Wave Relay Figma Prototype Brief

Phase 13 turns the existing safety/status surfaces into a single-window utility layout. This file is a brief for future Figma work and a source-of-truth note for the current JUCE implementation.

## First Screen

- Title: Wave Relay.
- One-line runtime scope: prepared-source playback engines exist, but user file loading and mode switching are not enabled yet.
- Two-column upper row:
  - Output Device: current Core Audio device, visible/active output count, rate/buffer, DVS/BlackHole hints, and output warnings.
  - Playback Truth: master volume slider plus bit-perfect/SRC/monitor-mode status.
- Middle row:
  - Source Metadata: read-only sidecar state and placeholder warning.
  - Warnings: consolidated warnings from device, playback, and metadata display models.
- Bottom row:
  - Meters: 32-channel program meter and mono downmix meter remain visible in the primary window.

## Required Visibility

- The 32-channel program meter must not be hidden behind tabs or optional panels.
- The mono downmix meter must stay in the same primary meter surface.
- Warning states must be visible without opening a settings view.
- Missing hardware proof must be stated separately from local meter or device visibility.
- Source metadata is display-only and must not imply routing changes.

## Boundaries

- The UI reads display models and timer-polled meter snapshots only.
- The UI must not call audio-thread-owned mutable state directly.
- No production per-channel faders are part of this phase.
- No file loader, transport, output-mode switch, or device reconfiguration UI is part of this phase.

## Current Implementation Notes

- JUCE implementation uses `Component`, `Label`, `GroupComponent`, `Slider`, and `Timer`.
- Meter polling cadence is model-owned by `recommendedMeterDisplayPollHz()` and currently 20 Hz.
- Warning text comes from UI-side display models.
- This brief is intentionally layout-first; final visual styling can be refined in Figma after source loading and transport states exist.
