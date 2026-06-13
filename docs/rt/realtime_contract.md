# Real-Time Audio Contract

This contract applies to all code reachable from the audio callback.

## Banned In The Audio Callback

Audio callback code must not:

- Allocate or free heap memory.
- Lock mutexes or use blocking synchronization.
- Wait on condition variables, semaphores, futures, or thread joins.
- Perform file I/O.
- Touch the filesystem.
- Log, print, or emit diagnostics.
- Call UI code or `MessageManager`.
- Use networking.
- Parse JSON, XML, or other structured text formats.
- Decode files.
- Analyze waveforms.
- Scan directories.
- Query metadata.
- Perform unbounded loops or work that depends on external latency.

## Allowed In The Audio Callback

Audio callback code may:

- Read and write the provided audio buffers.
- Run bounded DSP on preallocated state.
- Read simple atomics.
- Write simple atomics for meter values.
- Use stack variables with bounded lifetime and size.
- Apply parameter smoothing.
- Branch on real-time-safe state.
- Delegate to the real-time kernel.

All allowed work must be bounded, non-blocking, and allocation-free.

## UI To Audio Communication

UI code communicates with audio through real-time-safe handoff only:

- Simple atomics for scalar parameters.
- Lock-free queues only when bounded and preallocated.
- Immutable snapshots prepared outside the audio thread.
- Immutable decoded audio buffers published by pointer only after they are fully prepared outside the audio thread.
- Parameter values that are smoothed by audio-side DSP code before use.

UI code must never call into audio-thread-owned objects in a way that can block, allocate, or mutate shared state unsafely.

## Background To Audio Communication

Background workers communicate with audio by preparing data outside the callback and publishing it through a bounded, non-blocking handoff.

The audio thread may accept or ignore a prepared update, but it must not wait for it.
