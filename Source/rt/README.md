# Source/rt

Callback-reachable realtime audio code belongs here.

Current implementation:

- `AudioKernel` is the Phase 2 silence-only kernel plus Phase 4 internal channel-walk test-signal foundation.
- `InternalTestSignal` provides a bounded 32-channel channel walk for routing proof tests.
- `PlaybackEngine` provides bounded 1:1 and mono monitor playback modes plus smoothed master gain for already-prepared `juce::PositionableAudioSource` instances. User-file playback may only use the U3/U4-audited decoded `juce::MemoryAudioSource` handoff, not file-backed reader/transport/buffering sources. Transport uses atomic play intent/status/progress plus quiesced seek/reset for the memory source. Output-mode selection and UI progress formatting are configured outside the callback.
- `MeterHandoff` publishes a fixed latest source/file surface of CH001-CH030 plus LFE, JUCE RMS activity values, peaks, clip counts, and non-finite counts through fixed atomics.
- The callback host delegates to `PlaybackEngine::renderOneToOne`; with no prepared source it clears to silence.
- The app does not enable the channel-walk generator by default.
- The app can install a stopped decoded-memory runtime source after source-open preparation and expose Play, Pause, Stop, Seek, `1:1 discrete`, and `Mono downmix` controls for that source.

Rules:

- No allocation, locks, file I/O, logging, UI calls, networking, parser calls, or blocking waits in callback-reachable code.
- Prepare state outside the callback.
- Configure prepared sources and active output counts outside the callback.
- Play/Pause may update atomic intent outside the callback; Stop+reset and Seek must quiesce the callback before mutating source read position.
- The callback may publish fixed atomic progress/status, including `ended`; it must not format progress or touch the seek slider.
- Output-mode selection must remain outside the callback. Mono downmix is monitor-only and not bit-perfect.
- Quiesce the audio callback before source pointer replacement, source destruction, reset, or seek position changes.
- Configure playback output mode outside the callback.
- Configure master-volume target outside the callback; the callback may only read the atomic target and advance JUCE smoothing.
- Allocate scratch buffers and fixed meter handoff storage outside the callback.
- Keep callbacks thin and delegate to the realtime kernel.
- Mono monitor mode is an unnormalized deterministic sum to output channel 1 only; do not add stereo output, hidden normalization, or bass management without a new Reuse Decision.
- Do not add VU, PPM, LUFS, true-peak, or custom ballistics code in the callback without a new Reuse Decision. Current RMS activity uses prepared `juce::dsp::BallisticsFilter` instances.
- Keep internal test-signal generation gated as development/test infrastructure until a later milestone adds explicit UI or runtime control.
