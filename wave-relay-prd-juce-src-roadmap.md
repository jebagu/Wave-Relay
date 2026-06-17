# Wave Relay: Product Requirements Document

**Status:** Draft PRD  
**Primary platform:** macOS  
**Primary framework:** JUCE over Core Audio  
**Primary purpose:** Reliable WAV-family playback, visible metering, safe mono monitoring, and explicit multichannel output up to 31 channels.

## 1. Product Summary

Wave Relay is a macOS audio utility for playing WAV-family assets to any Core Audio output device. It should be simple enough for local listening, but robust enough for multichannel production checks, Dante Virtual Soundcard playback, and Sonic Sphere style output.

The app supports two source shapes:

1. A single interleaved WAV-family file with any readable source channel count.
2. A multi-mono folder containing one mono WAV-family file per source channel or track.

Wave Relay has one canonical multichannel surface:

- 31 logical channels total.
- Channels 1 through 30 are full-range speaker channels.
- Channel 31 is LFE.

This 31-channel source surface is always visible as a meter, regardless of the selected output device or output mode. A mono monitor meter is also always visible. These two meters are permanent diagnostic surfaces, not optional panels.

Wave Relay must play to any Core Audio output device. For local devices with one or two outputs, mono downmix is the expected listening mode. For Sonic Sphere or Dante use, the expected production path is a Core Audio device such as Dante Virtual Soundcard or another Dante-compatible interface exposing enough outputs.

The default product posture is conservative:

- Bit-perfect playback is preferred.
- Sample-rate conversion is off by default.
- Custom real-time audio infrastructure should be avoided.
- Use JUCE readers and JUCE/Core Audio abstractions first.
- Use external libraries only when JUCE is insufficient and the dependency is explicitly approved.
- Keep the audio callback thin, deterministic, and real-time safe.

## 2. Product Goals

Wave Relay should:

- Open and play a single WAV-family file.
- Open and play a multi-mono folder as one sample-aligned source.
- Support source files with any readable channel count.
- Route up to 31 channels 1:1 to a selected Core Audio output device.
- Ignore source channels above 31 in 1:1 output mode with a clear visible warning.
- Include all readable source channels, including channels above 31, in mono downmix mode when the reader can stream them safely.
- Play to any Core Audio output device.
- Support local monitor playback through mono downmix.
- Support Sonic Sphere style output through a 31-channel logical surface.
- Always show the 31-channel source meter.
- Always show the mono monitor meter.
- Provide global volume adjustment with clear bit-perfect status.
- Keep the interface simple, inspectable, and hard to misuse.
- Stream large files without loading them entirely into memory.
- Read basic metadata, album art references, and channel mapping from sidecars when present.
- Prepare for future telemetry publication to other apps without putting network or IPC work in the audio callback.

## 3. Target Users

Wave Relay is for:

- Sonic Sphere operators.
- Live event technicians.
- Broadcast engineers.
- Post-production engineers checking multichannel files.
- QA testers checking channel order and output-device behavior.
- Developers building and validating real-time audio paths.

## 4. Basic Release Scope

The first usable version should stay small.

Required basic features:

- Open one interleaved WAV-family file.
- Open one multi-mono folder.
- Play, pause, stop, and seek.
- Select any Core Audio output device.
- Select output mode: 1:1 discrete or mono downmix.
- Support the canonical 31-channel logical surface.
- Route at most 31 channels to hardware in 1:1 mode.
- Ignore channels above 31 in 1:1 mode and show the ignored count.
- Include all readable channels in mono downmix mode when safe.
- Always show a 31-channel source meter.
- Always show a mono monitor meter.
- Show basic file metadata.
- Show an album art placeholder.
- Read basic sidecar metadata when present.
- Provide global volume adjustment.
- Prefer bit-perfect playback.
- Show source/device sample-rate compatibility and SRC / not-bit-perfect status.
- Do not block playback solely because source rate and device rate do not match.
- When source and device rates differ, show a persistent SRC / not-bit-perfect indicator.
- Do not include a dedicated user-facing SRC engine, SRC quality selector, or custom SRC dependency in the basic release.
- Basic release may rely on JUCE/Core Audio's prepared playback path for required rate handling, but it must never silently play at the wrong speed or pitch.
- Use JUCE readers first.
- Use no required libsndfile dependency in the basic release.
- Keep the audio callback real-time safe.

Not required in the first usable version:

- Waveform overview.
- Timecode ruler.
- M3U playlist support.
- CSV validation export.
- Built-in channel walk generator.
- Local web UI.
- UDP telemetry.
- LFE generation.
- Generated LFE export.
- Solo or mute.
- PDF reports.
- Metadata editing.
- Arbitrary channel remapping.
- Dedicated managed SRC engine or SRC quality controls.
- External SRC dependencies.

## 5. Non-Goals

Wave Relay is not a DAW, renderer, editor, mixer, or Dante Controller replacement.

Out of scope:

- No destructive audio editing.
- No metadata editing.
- No arbitrary channel remapping in the basic release.
- No stereo downmix feature. Mono downmix only.
- No automix.
- No plugin hosting.
- No recording or capture.
- No loudness normalization.
- No EQ, compression, reverb, panning, or spatial rendering.
- No hidden bass management.
- No hidden sample-rate conversion. If source and device rates differ, playback may continue, but SRC / not-bit-perfect status must be visible.
- No file conversion pipeline in the basic release.
- No PDF reporting in the basic release.
- No network control in the basic release.
- No claim that visible meters prove physical Sonic Sphere speaker output.

## 6. Canonical Channel Surface

Wave Relay always uses a 31-channel logical meter surface.

Canonical labels:

- CH001 through CH030: full-range speaker channels.
- CH031: LFE.

For generic sources, labels may simply be channel numbers unless metadata or sidecar information provides better names.

For Sonic Sphere content, sidecar metadata may label the first 30 channels as speaker channels and channel 31 as LFE. If a Sonic Sphere source does not provide channel 31, the LFE meter remains visible and silent unless a future explicit LFE-generation mode provides it.

The 31-channel source meter is always visible even when:

- The selected output device is mono.
- The selected output device is stereo.
- The selected output device has 8 channels.
- The selected output device is BlackHole.
- The selected output device is Dante Virtual Soundcard.
- The selected output mode is mono downmix.
- The selected output mode is 1:1 discrete.

The mono monitor meter is also always visible. It shows what the mono monitor path would produce from all readable source channels, including channels above 31 when those channels are readable.

## 7. Source Support

### 7.1 Single interleaved WAV-family files

The app must support single-file playback for WAV-family assets readable by the selected reader.

Required behavior:

- Read the file channel count.
- Read the sample rate.
- Read the duration or sample count when available.
- Read bit depth or decoded format when available.
- Read embedded track names, bEXT, and iXML where available and supported.
- In 1:1 mode, map source channels 1 through 31 to output channels 1 through 31.
- In 1:1 mode, ignore source channels 32 and above.
- In mono downmix mode, include all readable source channels, including channels above 31.
- Show source channel count, active 1:1 width, ignored channel count, and mono downmix inclusion count.

### 7.2 Multi-mono folders

The app must support folders containing mono WAV-family files intended to play as one asset.

Required behavior:

- Resolve a deterministic file order.
- Prefer names containing CH001, CH002, CH003, and so on.
- Also accept obvious numeric prefixes such as 001, 002, 003.
- Reject or require confirmation for ambiguous ordering.
- Require every active file to be mono.
- Require every active file to have the same sample rate.
- Require every active file to have the same bit depth or decoded format category.
- Require every active file to have the same sample count for 1:1 playback.
- Do not permit mixed bit depths in generic multi-mono folders.
- In 1:1 mode, use at most the first 31 resolved files.
- In 1:1 mode, ignore files above 31 with a clear warning.
- In mono downmix mode, include all readable resolved mono files when safe.

### 7.3 Sonic Sphere compatible folders

Wave Relay should recognize Sonic Sphere style folders when obvious metadata or naming is present.

Recognition hints may include:

- Manifest or sidecar metadata.
- Channel labels such as CH001 through CH031.
- Speaker labels such as fey-001 through fey-030.
- LFE labels.
- Dante map or routing hints.
- Layout name or layout ID.

Sonic Sphere detection must improve labeling and validation, but it must not make generic WAV playback overly strict.

## 8. Output Modes

### 8.1 1:1 Discrete Output

1:1 mode maps source channels to output channels by index.

Behavior:

- Source channel 1 goes to output 1.
- Source channel 2 goes to output 2.
- Continue through source channel 31 to output 31.
- Channels above 31 are ignored.
- Unused device outputs above the active width are silent.
- If the selected device has fewer outputs than the active width, block playback with a clear error.
- Show a warning when any source channels are ignored.
- Do not normalize.
- Do not apply hidden gain.
- Do not apply hidden remapping.

1:1 mode is the production-confidence mode.

### 8.2 Mono Downmix Output

Mono downmix mode is for local monitoring and quick inspection.

Behavior:

- Downmix all readable source channels to one mono signal when safe.
- Include readable source channels above 31.
- Output the mono signal to device output channel 1 by default.
- Do not create stereo downmix.
- Do not create panned stereo.
- The mono meter is always visible, even when mono output is not selected.
- The downmix rule must be visible in the UI.
- Mono downmix is not bit-perfect and must be labeled that way.

Downmix calculation should be simple, bounded, deterministic, and prepared so it does not allocate in the callback.

### 8.3 Sonic Sphere 31-Channel Logical Profile

The Sonic Sphere profile uses Wave Relay's canonical 31-channel surface.

Behavior:

- CH001 through CH030 are full-range speaker channels.
- CH031 is LFE.
- Output channel 1 receives CH001.
- Output channel 30 receives CH030.
- Output channel 31 receives LFE.
- If the source provides only 30 channels, the LFE slot remains silent unless future explicit LFE generation is enabled.
- If the source provides fewer than the required production channels, production playback is blocked unless the user selects mono downmix or an inspection mode.
- If the output device exposes fewer than 31 channels, production 31-channel playback is blocked.

Dante Virtual Soundcard or another Dante/Core Audio device is the expected production target, but Wave Relay must still work with any Core Audio device that exposes enough outputs.

## 9. Always-Visible Metering

The UI must always show two meters:

1. The canonical 31-channel source meter.
2. The Mono Monitor Out meter.

These meters must be present regardless of output device and output mode.

### 9.1 31-channel source meter

The 31-channel source meter shows the canonical channel surface.

Required behavior:

- Always show all 31 source meter slots.
- Label CH001 through CH030 as speaker channels when Sonic Sphere mode or sidecar metadata is available.
- Label CH031 as LFE.
- For generic files, show channel numbers and any available track names.
- If a channel is silent or unavailable, show it as inactive or silent, not hidden.
- If source channels above 31 exist, show ignored count separately.

### 9.2 Mono Monitor Out meter

The Mono Monitor Out meter shows the mono monitor signal.

Required behavior:

- Always visible.
- Shows level for the mono signal derived from all readable source channels.
- Includes readable channels above 31 when possible.
- Reflects the same gain and downmix logic used by the actual mono monitor path.
- Remains visible even during 1:1 Dante or Sonic Sphere playback.

### 9.3 Meter computation

Basic release metering should include:

- Peak level.
- RMS level when implemented through approved JUCE meter ballistics.
- Clip indicator.
- Silence indicator where practical.
- Non-finite sample counter in diagnostics.

Meter accuracy must be verified through a data-driven test path, not by looking at moving bars alone. The project should keep deterministic fixtures with known per-channel RMS, peak, clip count, non-finite count, and silence/activity expectations, and compare published meter snapshots plus UI display-model output against those expected values with documented tolerances.

Future metering may add:

- VU ballistics.
- PPM ballistics.
- Hold/decay.
- Loudness or true peak using approved libraries only.

Meter data handoff must be real-time safe. The audio thread may publish bounded peak/clip statistics through atomics, latest-value slots, seqlock snapshots, or approved SPSC queues. The UI must read and draw at display cadence.

The audio thread must not repaint, format strings, allocate meter objects, parse metadata, or send network packets.

## 10. Volume and Bit-Perfect Status

Wave Relay must include a global volume adjustment.

Required behavior:

- Provide a master output volume control.
- Default production 1:1 volume should be unity gain, 0 dB.
- Show a clear status when playback is bit-perfect.
- Show a clear status when playback is not bit-perfect because volume is not unity, mono downmix is active, or SRC is active.
- Apply volume changes with smoothing to avoid clicks.
- The audio thread must not read UI controls directly.
- The UI publishes the target volume through a real-time-safe handoff.

Recommended UI labels:

- Bit-perfect: yes, when 1:1 mode is active, SRC is off, volume is unity, and no processing is active.
- Bit-perfect: no, when mono downmix, SRC, non-unity volume, LFE generation, solo/mute, or inspection processing is active.

## 11. Sample Rate and SRC Status Policy

Native-rate playback is preferred. SRC is allowed as a compatibility behavior, but it must never be hidden.

### 11.1 Default behavior

Default behavior:

- Wave Relay first prefers source-rate-equals-device-rate playback.
- If the selected Core Audio device can run at the source sample rate, that is the preferred path.
- If source sample rate and device sample rate differ, Wave Relay should not block playback solely because of that mismatch.
- When a mismatch exists, the UI must show a persistent `SRC ON` or equivalent not-bit-perfect indicator.
- Playback must never silently run at the wrong speed or pitch.
- If a mismatch is playable, the conversion path must be explicit in the app state, even when handled by JUCE or Core Audio.
- Basic release does not require a dedicated Wave Relay SRC engine, SRC quality selector, or external SRC dependency.
- Basic release may rely on JUCE/Core Audio's prepared playback path for rate handling, provided the status is visible and callback safety is audited.

Recommended UI states:

- `Bit-perfect`: 1:1 mode, no SRC, device sample rate equals source sample rate, volume at 0 dB, and no processing or inspection controls active.
- `Modified`: mono downmix, non-unity volume, inspection solo/mute, generated LFE, or other audible modification is active.
- `SRC ON`: sample-rate conversion is active or required because source and device rates differ. Playback is not bit-perfect.

### 11.2 Production 1:1 policy

For production 1:1 Sonic Sphere or Dante playback:

- Preferred production behavior is to run the whole path at the source rate, normally 48 kHz for Sonic Sphere style packages.
- Source rate, Core Audio device rate, and Dante network rate should match whenever practical.
- If rates do not match, Wave Relay may still play, but it must show a persistent warning such as `SRC ON: 44.1 kHz -> 48 kHz, not bit-perfect`.
- Rate mismatch should be treated as a production warning, not an automatic playback blocker.
- Operators should be able to see the source rate, device rate, and conversion direction before and during playback.

### 11.3 Best place for SRC

JUCE is the preferred SRC route. Wave Relay should not invent a custom SRC engine.

Allowed SRC placement:

- Preferred for the basic app: use a prepared JUCE playback/source chain when it safely handles the source/device-rate mismatch.
- Preferred for a future managed SRC feature: use JUCE SRC primitives or JUCE-compatible audio-source patterns first.
- All SRC construction, preparation, ratio setup, buffer allocation, seek flushing, and device-rate-change handling must happen outside the audio callback.
- Per-block SRC processing may occur only inside a prepared, audited JUCE source/resampler path that does not allocate, lock, log, do file I/O, parse metadata, update UI, or reconfigure itself in the callback.
- If a future prebuffered SRC stage is added, it should live in the non-real-time decode/prebuffer path before audio reaches the callback.

The callback must not create, destroy, reset, resize, ratio-change, or reconfigure SRC state.

### 11.4 SRC placement by output mode

For 1:1 discrete output:

- Use only the first 31 source channels for the active 1:1 program bus.
- Source channels above 31 are ignored in the 1:1 program bus.
- If SRC is active, preserve channel order exactly through conversion: source channel 1 to output 1 through source channel 31 to output 31.
- SRC must not introduce hidden gain, normalization, remapping, or bass management.

For mono downmix output:

- Mono downmix includes all readable source channels, including channels above 31 when safe.
- Preferred future managed pipeline: downmix at source rate first, then apply JUCE SRC to the single mono monitor bus if needed.
- This avoids wasting CPU on per-channel SRC for channels that will only feed the mono monitor.

For always-visible meters:

- The 31-channel source meter represents the canonical source surface: CH001-CH030 plus LFE.
- The Mono Monitor Out meter represents the mono monitor bus.
- If SRC is active, the basic release should show playback-output levels after the active playback path, including volume and SRC where applicable.
- Future diagnostics may add separate pre-SRC/source meters, but they are not required in the basic release.

### 11.5 Approved SRC implementation policy

SRC must use proven code. No handwritten SRC is allowed without explicit approval and a documented reuse decision.

Allowed order of preference when managed SRC becomes necessary:

1. JUCE SRC primitives or JUCE audio-source patterns.
2. Existing project patterns built around JUCE.
3. External SRC libraries only if JUCE is insufficient, with explicit dependency and license review.

External SRC libraries are not planned for the basic release. If JUCE proves insufficient later, evaluate external candidates through the audio library index and ADR process.

The basic release should not expose SRC quality controls. It should simply show when playback is native-rate, modified, or SRC/not-bit-perfect.

### 11.6 SRC lifecycle rules

All SRC state must be created, configured, and primed outside the audio callback.

Required behavior:

- Prepare any JUCE source/resampler before playback starts.
- Allocate temporary buffers before playback starts.
- Configure conversion ratios before playback starts.
- On seek, flush and re-prime SRC state outside the callback before playback resumes.
- On device sample-rate change, pause or stop playback, rebuild or reprepare the SRC path outside the callback, revalidate, then resume only when safe.
- On source change, destroy and rebuild SRC state off the audio thread.

Forbidden in the callback:

- No resampler construction.
- No resampler destruction.
- No dynamic buffer growth.
- No ratio reconfiguration.
- No file reads caused by SRC.
- No logging, warning formatting, or UI update from SRC code.

Sonic Sphere and Dante production expectation:

- 48 kHz should be the default production sample rate.
- Sample-rate pull-up/down should be avoided unless the full system intentionally uses it.
- Source/device/Dante mismatch is allowed only with visible SRC / not-bit-perfect status and should remain a production warning until the system is reconfigured to native rate.

## 12. Basic Metadata and Sidecar Support

Wave Relay should support loose, read-only sidecar metadata.

The goal is not to enforce a dense production standard by default. The goal is to show useful human metadata, album art, and channel mapping without making playback fragile.

### 12.1 Supported sidecar formats

Wave Relay should support all three sidecar families:

- YAML.
- JSON.
- XML.

Parsing must happen outside the audio callback.

The app should be forgiving:

- Missing sidecar is fine.
- Missing fields are fine.
- Unknown fields are fine.
- Extra fields are fine.
- Invalid optional fields should warn, not block generic playback.
- Strict validation applies only when the user selects a strict production package mode.

### 12.2 Sidecar discovery

For a single file, look near the file for obvious sidecars.

Reasonable discovery names:

- Same basename as the audio file with `.yaml`, `.yml`, `.json`, or `.xml`.
- `metadata.yaml`, `metadata.json`, or `metadata.xml`.
- `wave-relay.yaml`, `wave-relay.json`, or `wave-relay.xml`.
- `sonic-sphere.yaml`, `sonic-sphere.json`, or `sonic-sphere.xml`.
- `manifest.yaml`, `manifest.json`, or `manifest.xml`.

For a multi-mono folder, look in the folder root first.

If multiple sidecars exist, prefer explicit Wave Relay metadata, then Sonic Sphere metadata, then generic metadata, then embedded file metadata.

### 12.3 Basic metadata view

The default metadata panel should be short.

Show:

- Title.
- Artist.
- Album, program, collection, or project.
- Composer, producer, engineer, or source credit when present.
- Layout or profile name when present.
- Source type.
- Source channel count.
- Active output count.
- Duration.
- Sample rate.
- Bit depth or decoded format.
- Album art image if available.
- Album art placeholder if unavailable.
- Short channel summary.
- Warning or rights status if present.

Do not show dense manifest data by default.

### 12.4 Expanded metadata tray

The metadata panel must include an expandable tray for full details.

The expanded tray may show:

- Full parsed sidecar fields.
- Raw sidecar text where safe.
- Embedded bEXT and iXML metadata.
- Track names.
- Channel mapping.
- Speaker IDs.
- Intended output indexes.
- Layout IDs.
- Routing hints.
- Checksum hints.
- Notes.
- Warnings.
- Rights or public-playback status.
- Unknown fields.

### 12.5 Album art

Album art is referenced by path.

Required behavior:

- Sidecar may point to an image path.
- Relative paths resolve against the sidecar folder.
- If the image exists and is supported, display it.
- If the image is missing, show a placeholder.
- If the image is unreadable, show a placeholder and warning.
- Do not support embedded base64 artwork in the basic release.
- Do not decode images in the audio callback.

### 12.6 Channel mapping

Channel mapping is a key sidecar feature.

The sidecar may provide:

- Channel index.
- Channel label.
- Role.
- Speaker ID.
- Source file path.
- Intended output index.
- LFE designation.
- Notes.

Channel mapping should be used for:

- Labels.
- Validation.
- Warnings.
- Display.
- CSV report content in the future.

Channel mapping must not silently alter 1:1 production output in the basic release. Any future remapping feature must be explicit, mode-gated, visible, and separated from production 1:1 playback.

## 13. Core Audio Device Support

Wave Relay must enumerate Core Audio output devices and make device capability visible.

Device display should include:

- Device name.
- Output channel count.
- Current sample rate.
- Available sample rates when discoverable.
- Buffer size.
- Whether the device can support the selected output mode.
- Whether the device appears to be Dante Virtual Soundcard or a configured Dante-like target.

Important device rules:

- Do not assume the system default output is usable.
- Do not trust layout names alone for high channel counts.
- For 30- and 31-channel use, verify actual Core Audio stream configuration.
- Device disappearance during playback must pause or stop safely and output silence.
- Device reappearance may allow resume only after compatibility is rechecked.

## 14. Dante and Sonic Sphere Production Gate

Wave Relay may be considered locally functional before it is production-ready for Dante or Sonic Sphere. These are different claims.

Minimum acceptable Dante test gate:

1. DVS visibility gate.
   - Dante Virtual Soundcard is running.
   - DVS is visible to macOS/Core Audio.
   - DVS is visible to Wave Relay as an output device.
   - Wave Relay verifies at least 31 output channels through the correct Core Audio stream configuration path.

2. Network gate.
   - Dante uses a wired Ethernet interface.
   - Wi-Fi is not used for Dante audio.
   - Gigabit Ethernet is preferred, and should be required for production 31-channel playback.

3. DVS format gate.
   - DVS is configured for at least 31 x 31 channels.
   - For production Sonic Sphere use, DVS is configured at 48 kHz.
   - Bit depth is configured to the production target, normally 24-bit.
   - Sample-rate pull-up/down is off unless the whole Dante system intentionally uses it.

4. Dante Controller gate.
   - DVS appears in Dante Controller.
   - The intended receiver or processor appears in Dante Controller.
   - DVS and receiver are in the same clock domain.
   - Clock status is synced, not red.
   - Device is not muted due to clock loss.
   - Subscriptions from DVS transmit channels 1 through 31 to receiver channels 1 through 31 are present and healthy.
   - The Dante routing state is exported or documented.

5. Wave Relay signal gate.
   - Wave Relay plays a deterministic 31-channel test asset or channel-walk signal.
   - The 31-channel source meter shows only the active test channel at each step.
   - The Mono Monitor Out meter responds as expected.
   - No underruns are counted during the test.
   - Volume is at the intended production setting.
   - Bit-perfect status is clear.

6. Physical output proof gate.
   - A human or capture system verifies that channel 1 reaches speaker/output 1.
   - Continue sequentially through channel 30.
   - Verify LFE on channel 31.
   - Do not treat app meters, DVS visibility, or Dante subscriptions alone as physical speaker proof.

7. Soak gate.
   - Play 31-channel material or a deterministic loop for at least 30 minutes at the intended production buffer size.
   - No dropouts.
   - No device disconnects.
   - No clock warnings.
   - No unexpected mutes.
   - No increasing memory trend.
   - No audio-thread guardrail violations.

Pass labels:

- Local-ready: passes Core Audio local monitor tests.
- Multichannel-ready: passes local 31-channel virtual-device tests, such as a 32- or 64-channel BlackHole device with at least 31 usable outputs.
- Dante-ready: passes DVS and Dante Controller gates.
- Speaker-proven: passes physical channel walk or capture proof at the actual Sonic Sphere system.

## 15. Playback Controls

Required controls:

- Open File.
- Open Folder.
- Play.
- Pause.
- Stop.
- Seek.
- Output mode selector.
- Output device selector.
- Buffer size selector.
- Master volume.
- SRC status indicator.

Transport behavior:

- Play starts from current position.
- Pause preserves current position.
- Stop returns to start.
- Seek updates sample position accurately.
- Space toggles play and pause.
- Escape stops.
- Left and right arrows seek by a small fixed step, default 5 seconds.

## 16. Display Requirements

The app should make audio risk visible before playback starts.

Always show:

- Source path.
- Source type.
- Source channel count.
- Active 1:1 output width.
- Ignored source channel count.
- Mono downmix included channel count.
- Selected output mode.
- Selected Core Audio device.
- Device output channel count.
- Source sample rate.
- Device sample rate.
- Bit-perfect status.
- Master volume.
- SRC status.
- SRC warning badge when source and device rates differ or SRC is active.
- Duration.
- Current time.
- Remaining time.
- Validation status.
- Warning banner.
- 31-channel source meter.
- Mono Monitor Out meter.
- Basic metadata panel.
- Album art placeholder.

## 17. Real-Time Audio Requirements

The audio callback must stay thin and safe.

The audio callback must not:

- Allocate memory.
- Free memory.
- Resize containers.
- Open files.
- Read files from disk.
- Write files.
- Scan directories.
- Parse sidecars.
- Parse metadata.
- Parse YAML, JSON, or XML.
- Decode images.
- Compute checksums.
- Log or print.
- Format strings.
- Lock mutexes.
- Wait on condition variables.
- Sleep.
- Yield.
- Join threads.
- Call UI code.
- Call MessageManager.
- Call Objective-C or Swift runtime paths.
- Open sockets.
- Send UDP packets.
- Publish HTTP or WebSocket data.
- Create IPC resources.
- Reconfigure Core Audio devices.
- Create, delete, flush, ratio-change, or reconfigure SRC state.
- Run variable-time SRC setup work.

The audio callback may:

- Pull from prepared readers, transports, JUCE source/resampler paths, or device-rate buffers that have been audited for callback safety.
- Copy bounded audio blocks.
- Map up to 31 channels by index.
- Ignore source channels above 31 in 1:1 mode.
- Compute bounded mono downmix when it is part of the approved callback path, or consume a prepared mono bus when managed SRC is active.
- Apply smoothed master volume.
- Compute bounded peak and clip stats.
- Publish simple telemetry through preallocated real-time-safe handoff.
- Fill inactive outputs with silence.
- Output silence on underrun.

## 18. Architecture

Keep the app simple.

Main thread owns:

- UI.
- Transport buttons.
- File and folder selection.
- Device selection.
- Metadata display.
- Meter drawing.
- Error banners.

Preparation thread owns:

- File validation.
- Folder scanning.
- Filename ordering.
- Sidecar discovery.
- YAML, JSON, and XML parsing.
- Embedded metadata extraction.
- Album art path resolution.
- Reader creation.
- Sample count validation.
- Sample-rate compatibility checks.
- SRC status decision when source and device rates differ.
- JUCE SRC/source preparation when a managed SRC path exists.

Decoder or read-ahead thread owns:

- Disk reads.
- Decode into prepared buffers.
- Multi-mono alignment.
- Refill of approved buffers or queues.
- Optional prebuffered SRC processing only if a future managed SRC path uses a non-real-time decode/prebuffer stage.

Audio thread owns:

- Real-time callback.
- Prepared audio pull.
- 1:1 output mapping.
- Mono downmix math.
- Master volume smoothing.
- Inactive output silence.
- Peak and clip statistics.
- Real-time-safe meter publication.

Future telemetry publisher owns:

- Reading prepared snapshots from the non-real-time side.
- Publishing metadata and meters to other apps.
- Optional UDP sidecar mirror.
- Optional local web UI state.

No network, web, UDP, JSON formatting, or IPC setup may run on the audio callback.

## 19. Implementation Stack

Use JUCE as the primary app and audio framework.

Use JUCE for:

- Core Audio device enumeration where sufficient.
- Audio callback lifecycle.
- Audio buffers.
- Device selection.
- Basic GUI.
- Timers.
- Transport primitives where suitable.
- WAV-family readers where suitable.

File reader policy:

- Use JUCE readers first.
- Do not require libsndfile for the basic release.
- Evaluate libsndfile only if JUCE is insufficient for BWF, RF64, BW64, metadata, or wide-file robustness.
- Any libsndfile use requires explicit license and integration review.
- No custom WAV, BWF, RF64, or BW64 parser unless explicitly approved.

SRC implementation policy:

- No dedicated Wave Relay SRC engine is required for the basic release.
- Do not block playback solely because source and device sample rates differ.
- If source and device sample rates differ, show persistent SRC / not-bit-perfect status.
- Never silently play mismatched-rate material at the wrong speed or pitch.
- JUCE is the preferred SRC implementation path.
- Prefer JUCE primitives, JUCE AudioSource patterns, or existing JUCE-compatible project patterns before any external SRC dependency.
- Keep construction, preparation, ratio setup, buffer allocation, seek flushing, and reconfiguration outside the audio callback.
- Per-block SRC is acceptable only in a prepared, audited JUCE path that does not allocate, lock, log, do file I/O, parse metadata, update UI, or reconfigure itself in the callback.
- External SRC libraries are not planned for the basic release.
- Evaluate external SRC libraries only if JUCE is insufficient, and only after explicit license/dependency review and an ADR.
- Do not use time-stretch or pitch-shift libraries as ordinary SRC engines.
- Do not write custom SRC.
- Document the SRC choice in the audio surface registry and ADRs if it becomes a managed feature.

Metadata parser policy:

- Sidecar parsing is off the audio thread.
- Use existing libraries rather than custom parsers.
- JSON should use an approved library if needed.
- YAML and XML parsers require dependency review.
- Unknown fields should be preserved for display where practical.

Handoff policy:

- Single scalar values use atomics.
- Meter snapshots use atomics, latest-value slots, or approved seqlock pattern.
- Ordered streaming uses approved SPSC queue or JUCE-compatible buffering.
- Do not invent custom queues, seqlocks, or ring buffers unless no approved option fits and the decision is documented.

## 20. Testing Requirements

### 20.1 Required test assets

Create or collect:

- Mono WAV.
- Stereo WAV.
- 8-channel WAV.
- 31-channel WAV.
- 31-channel WAV.
- More-than-31-channel WAV if reader support allows.
- 44.1 kHz WAV for sample-rate mismatch indicator tests.
- 96 kHz WAV for sample-rate mismatch indicator tests.
- Same source rendered at 44.1 kHz and 48 kHz for future managed JUCE SRC comparison tests.
- Multi-mono folder with 1 file.
- Multi-mono folder with 2 files.
- Multi-mono folder with 30 files.
- Multi-mono folder with 31 files.
- Multi-mono folder with more than 31 files.
- Multi-mono folder with mismatched sample rates.
- Multi-mono folder with mismatched bit depths.
- Multi-mono folder with mismatched sample counts.
- Ambiguous filename-order fixture.
- Sidecar YAML fixture.
- Sidecar JSON fixture.
- Sidecar XML fixture.
- Sidecar with album art path.
- Sidecar with missing album art path.
- Sidecar with channel mapping.
- Sidecar with unknown fields.
- Invalid sidecar fixture that should warn but not block generic playback.

### 20.2 Required automated tests

Automated tests should verify:

- Channel-count detection.
- Output-device channel-count gating.
- 1:1 mapping through 31 channels.
- Ignored channel behavior above 31.
- Mono downmix includes all readable source channels.
- Mixed bit depths in multi-mono folders are rejected.
- Mismatched sample rates in multi-mono folders are rejected unless a future managed SRC/import path explicitly supports them.
- Mismatched sample counts are rejected for 1:1 playback.
- Ambiguous ordering requires confirmation or rejection.
- 31-channel source meter always has 31 source slots.
- Mono Monitor Out meter is always present.
- Sidecar metadata is read-only.
- YAML, JSON, and XML sidecars parse off the audio thread.
- Album art placeholder appears when art is missing.
- Volume smoothing avoids clicks.
- Bit-perfect status changes correctly.
- Source/device sample-rate mismatch does not block playback solely due to mismatch.
- Source/device sample-rate mismatch shows SRC / not-bit-perfect status.
- Mismatch playback never runs at the wrong speed or pitch.
- Managed SRC, when implemented, uses JUCE first.
- Managed SRC, when implemented, displays source rate, device rate, and conversion direction.
- SRC setup, buffer allocation, seek flush, and ratio changes happen outside the audio callback.
- Audio callback guardrails pass.
- No banned operation is reachable from the audio callback.

### 20.3 Required manual tests

Manual tests should include:

- Built-in Mac output in mono downmix.
- Headphones or stereo device in mono downmix.
- A small USB interface.
- BlackHole 32-channel or 64-channel local test with at least 31 usable outputs.
- Dante Virtual Soundcard visibility test.
- Dante Virtual Soundcard 31-channel output test.
- Full Dante Controller routing test.
- Sonic Sphere physical channel-walk test when hardware is available.

## 21. Acceptance Criteria

Wave Relay is acceptable for the basic release when:

- A mono WAV plays through built-in output.
- A stereo WAV plays through mono downmix.
- A multichannel WAV plays through mono downmix.
- A 31-channel WAV plays 1:1 to a 31+ channel Core Audio device.
- A source wider than 31 channels ignores channels above 31 in 1:1 mode and shows the ignored count.
- A source wider than 31 channels contributes all readable channels to the mono downmix when safe.
- A 31-file multi-mono folder plays 1:1 to a 31+ channel Core Audio device.
- Multi-mono folders with mixed bit depths are rejected.
- Multi-mono folders with mismatched sample counts are rejected for 1:1 playback.
- The 31-channel source meter is always visible.
- The Mono Monitor Out meter is always visible.
- The app can select any Core Audio output device.
- Device channel count is visible.
- Insufficient output channels block 1:1 playback.
- Volume control works with smoothing.
- Bit-perfect status is accurate.
- Source/device sample-rate mismatch does not block playback solely due to mismatch.
- If source and device sample rates differ, SRC / not-bit-perfect status is visible.
- Mismatched-rate playback does not run at the wrong speed or pitch.
- Dedicated managed SRC is not required for the basic release.
- Sidecar metadata displays in Basic view when present.
- Album art placeholder displays when no art is available.
- The expanded metadata tray shows full sidecar details.
- The audio callback passes real-time guardrails.
- UI remains responsive during load and playback.
- Unsupported sources produce clear errors and do not crash.

## 22. Roadmap

### 22.1 Metadata and inspection

Future features:

- Read-only bEXT metadata panel.
- Read-only iXML metadata panel.
- Track-name display for poly WAV files.
- Track-name display for multi-mono folders.
- Better album art display from sidecar path.
- Waveform overview generated off the audio thread.
- Timecode ruler when metadata exists.
- Per-channel clip indicators.
- Meter ballistics for display, such as VU or PPM style behavior.
- CSV validation report export.

### 22.2 Navigation and playlists

Future features:

- Previous and next file navigation within a folder.
- M3U and M3U8 support.
- Ordered playlist playback for local review.
- Simple recent files list.

### 22.3 Dante and Sonic Sphere diagnostics

Future features:

- Built-in 31-channel walk generator.
- Channel walk should cover CH001 through CH030 and LFE.
- Channel walk should produce an obvious signal on only one channel at a time.
- Channel walk should update the 31-channel source meter and Mono Monitor Out meter.
- Channel walk should be usable for Dante routing verification and physical speaker proof.
- Exportable Dante test result summary.

### 22.4 Telemetry and remote control

Future features:

- Internal public-state snapshot containing transport, metadata, device, meters, and warnings.
- Meter telemetry for other local apps.
- Metadata telemetry for other local apps.
- Optional meter ballistics in the telemetry snapshot if computationally reasonable.
- Optional UDP sidecar mirror for telemetry.
- Local web UI for control and monitoring from other devices on the same local network.
- LAN-only operation by default.
- No audio streaming through the local web UI in the basic design.
- No network work on the audio callback.

Recommended telemetry shape:

- Audio callback publishes minimal real-time-safe meter data.
- Non-real-time pump builds stable snapshots.
- UI reads snapshots.
- Future UDP or local web publisher reads snapshots.
- Network publisher never talks directly to the audio callback.

### 22.5 File format and reader robustness

Future decisions:

- Explicit RF64 read support gate.
- Explicit BW64 read support gate.
- Use JUCE readers first.
- Consider libsndfile only if JUCE fails a required RF64, BW64, BWF, or metadata case.
- Document any libsndfile license and distribution implications before integration.

### 22.6 Inspection-only controls

Future features:

- Inspection-only solo.
- Inspection-only mute.
- Clear separation from production 1:1 playback.
- Visual warning when solo or mute is active.
- Bit-perfect status must become false when solo or mute affects audible output.

### 22.7 LFE generation and export

Future features:

- Explicit live LFE generation when source content lacks LFE.
- LFE generation must be opt-in and visibly labeled.
- LFE generation must not be hidden production bass management.
- Generated LFE can feed the LFE source slot when no source LFE track exists.
- Ability to save generated LFE as separate mono WAV files.
- Generated LFE export is limited to mono WAV at the source sample rate and source duration.
- All analysis, filtering setup, and export file writing must happen outside the audio callback.

### 22.8 Managed JUCE SRC compatibility playback

Future features:

- Add an explicit managed SRC implementation after native-rate playback is stable.
- JUCE is the preferred SRC path.
- Prefer JUCE primitives, JUCE AudioSource patterns, or JUCE-compatible project patterns.
- Add SRC diagnostics showing source rate, device rate, conversion direction, and not-bit-perfect status.
- Add tests for 44.1 kHz to 48 kHz and 96 kHz to 48 kHz compatibility playback.
- Add tests proving SRC state is created, flushed, and rebuilt outside the audio callback.
- Add tests proving SRC playback does not allocate, lock, log, parse metadata, touch UI, or reconfigure inside the callback.
- Consider external SRC libraries only if JUCE is insufficient and after explicit dependency review.

## 23. Roadmap Order

Recommended implementation order:

1. Build the JUCE app skeleton and thin audio callback.
2. Add Core Audio device selection.
3. Add single WAV playback.
4. Add mono downmix playback.
5. Add the always-visible 31-channel source meter and Mono Monitor Out meter.
6. Add global volume and bit-perfect status.
7. Add source/device sample-rate mismatch detection and SRC / not-bit-perfect indicator UI.
8. Add multi-mono folder playback.
9. Add 1:1 31-channel output.
10. Add basic sidecar reading for YAML, JSON, and XML.
11. Add album art placeholder and path-based artwork display.
12. Add Sonic Sphere labels for 30 full-range channels plus one LFE channel.
13. Add BlackHole 32 or 64-channel local test gate.
14. Add Dante Virtual Soundcard test gate.
15. Add managed JUCE SRC compatibility playback only after native-rate playback is stable.
16. Add future features only after the basic release is stable.

## 24. Resolved Product Decisions

Resolved decisions:

- The app is called Wave Relay.
- The canonical meter surface is always 31 source channels.
- The canonical surface is 30 full-range speaker channels plus one LFE channel.
- The 31-channel source meter is always visible.
- The Mono Monitor Out meter is always visible.
- Both meters are visible regardless of selected output device.
- Mono downmix includes all readable source channels, including channels above 31.
- Local monitor downmix is mono only.
- Generic multi-mono folders may not mix bit depths.
- Use JUCE readers first.
- Do not require libsndfile for the basic release.
- Dedicated managed SRC is not required for the basic release.
- Source/device sample-rate mismatch does not block playback solely due to mismatch.
- If source and device rates differ, SRC / not-bit-perfect status must be visible.
- Mismatched-rate playback must never run at the wrong speed or pitch.
- JUCE is the preferred SRC path.
- Future managed SRC should use JUCE primitives, JUCE AudioSource patterns, or JUCE-compatible project patterns before any external SRC dependency.
- External SRC libraries require explicit review and an ADR if JUCE proves insufficient.
- Bit-perfect playback is preferred.
- Provide global volume adjustment.
- Sidecar metadata supports YAML, JSON, and XML.
- Sidecar metadata is read-only.
- Album art is referenced by path, not embedded.
- Validation report export should be CSV first.
- A built-in 31-channel walk generator belongs on the roadmap.
- Local web UI belongs on the roadmap.
- Future telemetry may publish metadata and meters to other apps, but not from the audio callback.
- Generated LFE export is limited to mono WAV at source sample rate and duration.

## 25. Implementation Principle

Wave Relay should stay boring.

When in doubt, prefer:

- JUCE built-ins.
- Existing project patterns.
- Approved libraries.
- Clear validation.
- Visible warnings.
- Silence instead of risky output.
- Bit-perfect behavior by default.
- Native-rate playback preferred, with visible SRC status when conversion occurs.
- Mono downmix for local listening.
- Small increments over clever architecture.

The product should make the important truths visible:

- What source is loaded.
- How many channels are readable.
- Which channels are active.
- Which channels are ignored.
- Whether mono downmix includes all readable channels.
- Which output device is selected.
- How many output channels the device exposes.
- Whether playback is bit-perfect.
- Whether SRC is active.
- Whether the Dante/Sonic Sphere output has only been locally verified or physically proven.
