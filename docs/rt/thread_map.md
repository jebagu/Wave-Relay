# Real-Time Thread Map

This project separates UI, audio, and background ownership. Keep thread boundaries explicit in every audio-related change.

Current state: this checkout contains planning docs and setup guardrails only. No `.jucer`, generated Xcode project, JUCE callback implementation, UI implementation, or background worker implementation exists yet.

## UI Thread

The UI thread owns:

- JUCE `Component` instances.
- Sliders, buttons, menus, labels, and other controls.
- Painting and layout.
- File choosers and user interaction.
- Display-only state derived from audio or background work.

UI objects must not be called from the audio thread.

Current implementation status:

- No UI source files are present yet.

## Audio Thread

The audio thread owns only:

- The audio callback.
- Callback-reachable realtime kernel or processor state.
- Preallocated DSP state.
- Simple atomics.
- Audio buffers passed into the callback.

The audio callback must stay thin and delegate realtime work to the registered realtime surface.

The audio thread must never call:

- UI code.
- File I/O.
- Logging.
- Locks or mutexes.
- Networking.
- JSON or XML parsing.
- Filesystem access.
- Blocking waits or condition variables.
- Heap allocation.

Current implementation status:

- No audio callback entry point exists yet.
- Future audio callback work is blocked until the JUCE project exists and a Reuse Decision is written.

## Background Work

Background work owns:

- File I/O.
- Decoding.
- Waveform analysis.
- Scanning.
- Metadata.
- Any slow, blocking, or unpredictable work.

Background workers may prepare immutable or preallocated data for the audio thread, but handoff must be non-blocking and must not require the audio thread to allocate, lock, parse, or wait.

Current implementation status:

- No background worker source files are present yet.
