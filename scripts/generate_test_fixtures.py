#!/usr/bin/env python3
"""Generate deterministic, self-validating Wave Relay fixtures.

The generated WAV/sidecar files are test inputs only. They stay outside app
runtime paths and are ignored by Git; the stable manifest and behavior table are
tracked docs that describe how to regenerate and validate them.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import shutil
import struct
import tempfile
import wave
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Iterable


GENERATOR_VERSION = 2
FIXTURE_SCHEMA_VERSION = "wave-relay-fixtures-v2"
SAMPLE_RATE = 48_000
DEFAULT_FRAMES = 256
CHANNEL_WALK_FRAMES_PER_CHANNEL = 16
CHANNEL_WALK_33_FRAMES_PER_CHANNEL = 8
IMPULSE_FRAMES = 129
STAT_TOLERANCE = 1.0 / 32767.0


@dataclass(frozen=True)
class Fixture:
    relative_path: str
    kind: str
    proof_purpose: str
    expected_behavior: str
    expected_validation: str
    channels: int | None = None
    frames: int | None = None
    sample_rate: int | None = None
    bits_per_sample: int | None = None
    expected_warnings: tuple[str, ...] = ()
    expected_stats: dict | None = None
    alignment_markers: tuple[dict, ...] = ()
    active_channel_windows: tuple[dict, ...] = ()
    expected_silent_channels: tuple[int, ...] = ()


def sample_to_pcm(sample: float, sample_width: int) -> bytes:
    if sample_width == 2:
        value = max(-32768, min(32767, int(round(sample * 32767.0))))
        return struct.pack("<h", value)

    if sample_width == 3:
        value = max(-8388608, min(8388607, int(round(sample * 8388607.0))))
        if value < 0:
            value += 1 << 24
        return bytes((value & 0xff, (value >> 8) & 0xff, (value >> 16) & 0xff))

    raise ValueError(f"unsupported sample width: {sample_width}")


def pcm_to_sample(payload: bytes, sample_width: int) -> float:
    if sample_width == 2:
        return struct.unpack("<h", payload)[0] / 32767.0

    if sample_width == 3:
        value = payload[0] | (payload[1] << 8) | (payload[2] << 16)
        if value & 0x800000:
            value -= 1 << 24
        return value / 8388607.0

    raise ValueError(f"unsupported sample width: {sample_width}")


def square(frame: int, period: int, amplitude: float) -> float:
    return amplitude if (frame % period) < (period // 2) else -amplitude


def sine(frame: int, frequency: float, amplitude: float, sample_rate: int = SAMPLE_RATE) -> float:
    return math.sin((2.0 * math.pi * frequency * frame) / sample_rate) * amplitude


def write_wav(
    path: Path,
    channels: int,
    frames: int,
    bits_per_sample: int,
    generator: Callable[[int, int], float],
    sample_rate: int = SAMPLE_RATE,
) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    sample_width = bits_per_sample // 8

    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(channels)
        wav.setsampwidth(sample_width)
        wav.setframerate(sample_rate)

        payload = bytearray()
        for frame in range(frames):
            for channel in range(channels):
                payload.extend(sample_to_pcm(generator(frame, channel), sample_width))

        wav.writeframes(bytes(payload))


def write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 64), b""):
            digest.update(block)
    return digest.hexdigest()


def wav_info(path: Path) -> dict[str, int]:
    with wave.open(str(path), "rb") as wav:
        return {
            "channels": wav.getnchannels(),
            "frames": wav.getnframes(),
            "sample_rate": wav.getframerate(),
            "bits_per_sample": wav.getsampwidth() * 8,
        }


def read_wav_channels(path: Path) -> list[list[float]]:
    with wave.open(str(path), "rb") as wav:
        channels = wav.getnchannels()
        frames = wav.getnframes()
        sample_width = wav.getsampwidth()
        raw = wav.readframes(frames)

    decoded = [[] for _ in range(channels)]
    cursor = 0
    for _frame in range(frames):
        for channel in range(channels):
            decoded[channel].append(pcm_to_sample(raw[cursor : cursor + sample_width], sample_width))
            cursor += sample_width

    return decoded


def channel_stats(samples: list[float]) -> dict[str, float | int]:
    if not samples:
        return {
            "peak_abs": 0.0,
            "rms": 0.0,
            "dc_offset": 0.0,
            "clip_count": 0,
            "nonzero_count": 0,
        }

    peak_abs = max(abs(sample) for sample in samples)
    rms = math.sqrt(sum(sample * sample for sample in samples) / len(samples))
    dc_offset = sum(samples) / len(samples)
    clip_count = sum(1 for sample in samples if abs(sample) >= 1.0)
    nonzero_count = sum(1 for sample in samples if abs(sample) > STAT_TOLERANCE)

    return {
        "peak_abs": round(peak_abs, 8),
        "rms": round(rms, 8),
        "dc_offset": round(dc_offset, 8),
        "clip_count": clip_count,
        "nonzero_count": nonzero_count,
    }


def stats_for_wav(path: Path) -> dict:
    channels = read_wav_channels(path)
    per_channel = [channel_stats(channel) for channel in channels]
    return {
        "tolerance": STAT_TOLERANCE,
        "per_channel": per_channel,
        "overall": {
            "peak_abs": max((channel["peak_abs"] for channel in per_channel), default=0.0),
            "clip_count": sum(int(channel["clip_count"]) for channel in per_channel),
            "nonzero_count": sum(int(channel["nonzero_count"]) for channel in per_channel),
        },
    }


def impulse_markers(channels: int, frames: int) -> tuple[dict, ...]:
    marker_frames = (0, 1, 15, 16, 17, 31, 32, 33, 63, 64, 65, frames // 2, frames - 1)
    markers = []
    for index, frame in enumerate(marker_frames):
        channel = (index % channels) + 1
        markers.append(
            {
                "channel": channel,
                "source_frame": frame,
                "expected_output_frame": frame,
                "amplitude": 0.75,
            }
        )
    return tuple(markers)


def active_windows(channels: int, frames_per_channel: int) -> tuple[dict, ...]:
    return tuple(
        {
            "start_frame": channel * frames_per_channel,
            "frame_count": frames_per_channel,
            "active_channel": channel + 1,
            "amplitude": 0.2 if channels == 32 else 0.18,
        }
        for channel in range(channels)
    )


def group_validation_cases() -> list[dict]:
    return [
        {
            "path": "multi_mono/valid_32",
            "proof_purpose": "multi-mono alignment",
            "expected_validation": "pass",
            "expected_channels": 32,
            "expected_warnings": [],
        },
        {
            "path": "multi_mono/mismatched_sample_count",
            "proof_purpose": "negative multi-mono validation",
            "expected_validation": "fail",
            "expected_warnings": ["mismatched sample count"],
        },
        {
            "path": "multi_mono/mixed_bit_depth",
            "proof_purpose": "negative multi-mono validation",
            "expected_validation": "fail",
            "expected_warnings": ["mixed bit depth"],
        },
        {
            "path": "multi_mono/sample_rate_mismatch",
            "proof_purpose": "negative multi-mono validation",
            "expected_validation": "fail",
            "expected_warnings": ["mixed sample rate"],
        },
        {
            "path": "multi_mono/ambiguous_ordering",
            "proof_purpose": "negative multi-mono validation",
            "expected_validation": "fail",
            "expected_warnings": ["ambiguous filename ordering"],
        },
    ]


def generate(root: Path) -> list[Fixture]:
    if root.exists():
        shutil.rmtree(root)
    root.mkdir(parents=True)

    fixtures: list[Fixture] = []

    def add_wav(
        relative_path: str,
        kind: str,
        proof_purpose: str,
        expected_behavior: str,
        expected_validation: str,
        channels: int,
        frames: int,
        bits_per_sample: int,
        generator: Callable[[int, int], float],
        sample_rate: int = SAMPLE_RATE,
        expected_warnings: tuple[str, ...] = (),
        alignment_markers: tuple[dict, ...] = (),
        active_channel_windows: tuple[dict, ...] = (),
        expected_silent_channels: tuple[int, ...] = (),
    ) -> None:
        write_wav(root / relative_path, channels, frames, bits_per_sample, generator, sample_rate)
        fixtures.append(
            Fixture(
                relative_path=relative_path,
                kind=kind,
                proof_purpose=proof_purpose,
                expected_behavior=expected_behavior,
                expected_validation=expected_validation,
                channels=channels,
                frames=frames,
                sample_rate=sample_rate,
                bits_per_sample=bits_per_sample,
                expected_warnings=expected_warnings,
                alignment_markers=alignment_markers,
                active_channel_windows=active_channel_windows,
                expected_silent_channels=expected_silent_channels,
            )
        )

    def add_sidecar(
        relative_path: str,
        text: str,
        kind: str,
        proof_purpose: str,
        expected_behavior: str,
        expected_validation: str,
        expected_warnings: tuple[str, ...] = (),
    ) -> None:
        write_text(root / relative_path, text)
        fixtures.append(
            Fixture(
                relative_path=relative_path,
                kind=kind,
                proof_purpose=proof_purpose,
                expected_behavior=expected_behavior,
                expected_validation=expected_validation,
                expected_warnings=expected_warnings,
            )
        )

    # Existing fixture paths kept stable for current tests.
    add_wav(
        "single/mono_silence_48k_16bit.wav",
        "single_wav_valid",
        "silence",
        "valid mono silence source",
        "pass",
        1,
        DEFAULT_FRAMES,
        16,
        lambda _frame, _channel: 0.0,
        expected_silent_channels=(1,),
    )

    add_wav(
        "single/stereo_amplitude_48k_16bit.wav",
        "single_wav_valid",
        "pass-through",
        "valid stereo source with different channel amplitudes",
        "pass",
        2,
        DEFAULT_FRAMES,
        16,
        lambda frame, channel: square(frame, 32 if channel == 0 else 24, 0.25 if channel == 0 else 0.125),
    )

    add_wav(
        "single/interleaved_32ch_channel_walk_48k_16bit.wav",
        "single_wav_valid",
        "channel identity",
        "valid 32-channel interleaved channel-walk source",
        "pass",
        32,
        32 * CHANNEL_WALK_FRAMES_PER_CHANNEL,
        16,
        lambda frame, channel: 0.2 if channel == (frame // CHANNEL_WALK_FRAMES_PER_CHANNEL) else 0.0,
        active_channel_windows=active_windows(32, CHANNEL_WALK_FRAMES_PER_CHANNEL),
    )

    add_wav(
        "single/interleaved_33ch_channel_walk_48k_16bit.wav",
        "single_wav_expected_warning",
        "channel identity",
        "valid wider-than-32 source; future 1:1 routing should ignore channels above 32 and keep mono monitor eligibility",
        "pass_with_warning",
        33,
        33 * CHANNEL_WALK_33_FRAMES_PER_CHANNEL,
        16,
        lambda frame, channel: 0.18 if channel == (frame // CHANNEL_WALK_33_FRAMES_PER_CHANNEL) else 0.0,
        expected_warnings=("source wider than 32 channels",),
        active_channel_windows=active_windows(33, CHANNEL_WALK_33_FRAMES_PER_CHANNEL),
    )

    add_wav(
        "single/clipped_48k_16bit.wav",
        "single_wav_expected_warning",
        "clip accounting",
        "valid source containing full-scale samples for future clipping warnings",
        "pass_with_warning",
        2,
        64,
        16,
        lambda frame, channel: 1.0 if (frame + channel) % 2 == 0 else -1.0,
        expected_warnings=("full-scale samples",),
    )

    silence_specs = (
        ("single/stereo_silence_48k_16bit.wav", 2),
        ("single/interleaved_32ch_silence_48k_16bit.wav", 32),
    )
    for relative_path, channels in silence_specs:
        add_wav(
            relative_path,
            "single_wav_valid",
            "silence",
            f"valid {channels}-channel silence source",
            "pass",
            channels,
            DEFAULT_FRAMES,
            16,
            lambda _frame, _channel: 0.0,
            expected_silent_channels=tuple(range(1, channels + 1)),
        )

    pass_through_specs = (
        ("single/mono_tone_1k_48k_16bit.wav", 1),
        ("single/interleaved_8ch_identity_48k_16bit.wav", 8),
        ("single/interleaved_31ch_identity_48k_16bit.wav", 31),
    )
    for relative_path, channels in pass_through_specs:
        add_wav(
            relative_path,
            "single_wav_valid",
            "pass-through",
            f"valid {channels}-channel pass-through identity source",
            "pass",
            channels,
            DEFAULT_FRAMES,
            16,
            lambda frame, channel, channels=channels: sine(frame, 250.0 + (channel * 37.0), 0.05 + (0.005 * (channel % 8))),
        )

    markers = impulse_markers(32, IMPULSE_FRAMES)
    marker_lookup = {(marker["channel"], marker["source_frame"]): marker["amplitude"] for marker in markers}
    add_wav(
        "single/interleaved_32ch_impulse_alignment_48k_16bit.wav",
        "single_wav_valid",
        "frame alignment",
        "valid 32-channel impulse fixture with block-boundary alignment markers",
        "pass",
        32,
        IMPULSE_FRAMES,
        16,
        lambda frame, channel: marker_lookup.get((channel + 1, frame), 0.0),
        alignment_markers=markers,
    )

    for rate in (44_100, 48_000, 96_000):
        add_wav(
            f"single/mono_tone_1k_{rate // 1000 if rate != 44_100 else '44k1'}_16bit.wav",
            "single_wav_valid",
            "sample-rate mismatch",
            f"valid 1 kHz mono source at {rate} Hz for SRC/status tests",
            "pass",
            1,
            DEFAULT_FRAMES,
            16,
            lambda frame, _channel, rate=rate: sine(frame, 1000.0, 0.25, rate),
            sample_rate=rate,
        )

    add_wav(
        "single/mono_downmix_known_sum_48k_16bit.wav",
        "single_wav_valid",
        "mono downmix",
        "valid fixture with known finite mono sum across four channels",
        "pass",
        4,
        64,
        16,
        lambda frame, channel: (0.05 * (channel + 1)) if frame == 0 else 0.0,
    )

    add_wav(
        "single/mono_downmix_above_32_48k_16bit.wav",
        "single_wav_expected_warning",
        "mono downmix",
        "valid 33-channel fixture proving source channel 33 contributes to mono monitor",
        "pass_with_warning",
        33,
        64,
        16,
        lambda frame, channel: 0.25 if frame == 0 and channel in (0, 32) else 0.0,
        expected_warnings=("source wider than 32 channels",),
    )

    add_wav(
        "single/mono_downmix_hot_sum_48k_16bit.wav",
        "single_wav_expected_warning",
        "mono downmix",
        "valid hot multichannel fixture for future mono downmix clip accounting",
        "pass_with_warning",
        8,
        64,
        16,
        lambda frame, channel: 0.2 if frame == 0 and channel < 8 else 0.0,
        expected_warnings=("mono sum can exceed full scale",),
    )

    for channel in range(32):
        add_wav(
            f"multi_mono/valid_32/CH{channel + 1:03d}.wav",
            "multi_mono_valid",
            "multi-mono alignment",
            "valid 32-file multi-mono set with deterministic CH001-CH032 ordering",
            "pass",
            1,
            DEFAULT_FRAMES,
            16,
            lambda frame, _channel, channel_index=channel: square(frame, 16 + (channel_index % 5), 0.05 + (channel_index * 0.002)),
        )

    add_wav(
        "multi_mono/mismatched_sample_count/CH001.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: mismatched sample count",
        "fail",
        1,
        DEFAULT_FRAMES,
        16,
        lambda frame, _channel: square(frame, 24, 0.12),
        expected_warnings=("mismatched sample count",),
    )
    add_wav(
        "multi_mono/mismatched_sample_count/CH002.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: mismatched sample count",
        "fail",
        1,
        DEFAULT_FRAMES // 2,
        16,
        lambda frame, _channel: square(frame, 24, 0.12),
        expected_warnings=("mismatched sample count",),
    )

    add_wav(
        "multi_mono/mixed_bit_depth/CH001.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: mixed bit depth",
        "fail",
        1,
        DEFAULT_FRAMES,
        16,
        lambda frame, _channel: square(frame, 24, 0.12),
        expected_warnings=("mixed bit depth",),
    )
    add_wav(
        "multi_mono/mixed_bit_depth/CH002.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: mixed bit depth",
        "fail",
        1,
        DEFAULT_FRAMES,
        24,
        lambda frame, _channel: square(frame, 24, 0.12),
        expected_warnings=("mixed bit depth",),
    )

    add_wav(
        "multi_mono/sample_rate_mismatch/CH001.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: mixed sample rate",
        "fail",
        1,
        DEFAULT_FRAMES,
        16,
        lambda frame, _channel: square(frame, 24, 0.12),
        sample_rate=44_100,
        expected_warnings=("mixed sample rate",),
    )
    add_wav(
        "multi_mono/sample_rate_mismatch/CH002.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: mixed sample rate",
        "fail",
        1,
        DEFAULT_FRAMES,
        16,
        lambda frame, _channel: square(frame, 24, 0.12),
        sample_rate=SAMPLE_RATE,
        expected_warnings=("mixed sample rate",),
    )

    add_wav(
        "multi_mono/ambiguous_ordering/left.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: ambiguous filename ordering",
        "fail",
        1,
        DEFAULT_FRAMES,
        16,
        lambda frame, _channel: square(frame, 32, 0.11),
        expected_warnings=("ambiguous filename ordering",),
    )
    add_wav(
        "multi_mono/ambiguous_ordering/right.wav",
        "multi_mono_expected_failure",
        "negative multi-mono validation",
        "expected failure: ambiguous filename ordering",
        "fail",
        1,
        DEFAULT_FRAMES,
        16,
        lambda frame, _channel: square(frame, 28, 0.10),
        expected_warnings=("ambiguous filename ordering",),
    )

    add_sidecar(
        "sidecars/valid_metadata.json",
        json.dumps(
            {
                "title": "Wave Relay Fixture",
                "artist": "Sonic Sphere",
                "album": "Wave Relay Test Album",
                "channels": 32,
                "album_art": "artwork/fixture-cover.png",
                "notes": "Display-only sidecar metadata fixture.",
            },
            indent=2,
            sort_keys=True,
        )
        + "\n",
        "sidecar_valid",
        "sidecar metadata",
        "valid display-only sidecar metadata",
        "pass",
    )
    add_sidecar(
        "sidecars/valid_metadata.yaml",
        (
            "title: Wave Relay Fixture\n"
            "artist: Sonic Sphere\n"
            "album: Wave Relay Test Album\n"
            "channels: 32\n"
            "album_art: artwork/fixture-cover.png\n"
            "notes: Display-only sidecar metadata fixture.\n"
        ),
        "sidecar_valid",
        "sidecar metadata",
        "valid display-only sidecar metadata",
        "pass",
    )
    add_sidecar(
        "sidecars/valid_metadata.xml",
        (
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<waveRelayFixture>\n"
            "  <title>Wave Relay Fixture</title>\n"
            "  <artist>Sonic Sphere</artist>\n"
            "  <album>Wave Relay Test Album</album>\n"
            "  <channels>32</channels>\n"
            "  <albumArt>artwork/fixture-cover.png</albumArt>\n"
            "  <notes>Display-only sidecar metadata fixture.</notes>\n"
            "</waveRelayFixture>\n"
        ),
        "sidecar_valid",
        "sidecar metadata",
        "valid display-only sidecar metadata",
        "pass",
    )
    add_sidecar(
        "sidecars/invalid_metadata.json",
        "{\n  \"title\": \"Broken Fixture\",\n  \"channels\": 32,\n",
        "sidecar_expected_failure",
        "sidecar metadata",
        "expected failure: invalid JSON sidecar",
        "fail",
        expected_warnings=("invalid JSON sidecar",),
    )
    add_sidecar(
        "sidecars/unknown_fields_metadata.json",
        json.dumps(
            {
                "title": "Wave Relay Unknown Fields Fixture",
                "artist": "Sonic Sphere",
                "channels": 32,
                "future_nested": {"ignore_me": True},
                "future_array": [1, 2, 3],
            },
            indent=2,
            sort_keys=True,
        )
        + "\n",
        "sidecar_valid",
        "sidecar metadata",
        "valid sidecar with unknown fields that should be tolerated",
        "pass",
    )
    add_sidecar(
        "sidecars/missing_art_metadata.json",
        json.dumps(
            {
                "title": "Wave Relay Missing Art Fixture",
                "artist": "Sonic Sphere",
                "channels": 32,
                "album_art": "artwork/missing-fixture-cover.png",
            },
            indent=2,
            sort_keys=True,
        )
        + "\n",
        "sidecar_expected_warning",
        "sidecar metadata",
        "valid sidecar with missing album-art reference for placeholder behavior",
        "pass_with_warning",
        expected_warnings=("missing album art",),
    )

    return sorted(fixtures, key=lambda fixture: fixture.relative_path)


def manifest_for(root: Path, fixtures: Iterable[Fixture]) -> dict:
    entries = []

    for fixture in fixtures:
        path = root / fixture.relative_path
        entry = {
            "relative_path": fixture.relative_path,
            "kind": fixture.kind,
            "proof_purpose": fixture.proof_purpose,
            "expected_behavior": fixture.expected_behavior,
            "expected_validation": fixture.expected_validation,
            "expected_warnings": list(fixture.expected_warnings),
            "bytes": path.stat().st_size,
            "sha256": sha256(path),
        }

        if fixture.relative_path.endswith(".wav"):
            info = wav_info(path)
            entry.update(info)

            expected = {
                "channels": fixture.channels,
                "frames": fixture.frames,
                "sample_rate": fixture.sample_rate,
                "bits_per_sample": fixture.bits_per_sample,
            }

            if info != expected:
                raise RuntimeError(f"metadata mismatch for {fixture.relative_path}: {info} != {expected}")

            entry["expected_stats"] = fixture.expected_stats or stats_for_wav(path)

            if fixture.alignment_markers:
                entry["alignment_markers"] = list(fixture.alignment_markers)

            if fixture.active_channel_windows:
                entry["active_channel_windows"] = list(fixture.active_channel_windows)

            if fixture.expected_silent_channels:
                entry["expected_silent_channels"] = list(fixture.expected_silent_channels)

        entries.append(entry)

    return {
        "generator": "scripts/generate_test_fixtures.py",
        "generator_version": GENERATOR_VERSION,
        "fixture_schema_version": FIXTURE_SCHEMA_VERSION,
        "fixture_root": "tests/fixtures/generated",
        "stat_tolerance": STAT_TOLERANCE,
        "total_files": len(entries),
        "total_bytes": sum(entry["bytes"] for entry in entries),
        "group_validation_cases": group_validation_cases(),
        "entries": entries,
    }


def write_manifest_docs(manifest: dict, manifest_path: Path, behavior_path: Path) -> None:
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    manifest_path.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")

    lines = [
        "# Generated Fixture Behavior",
        "",
        "Generated by `scripts/generate_test_fixtures.sh`.",
        "",
        "The fixture files live under `tests/fixtures/generated/` and are intentionally ignored by Git. Regenerate them before source-loading tests.",
        "",
        f"- Fixture schema: `{manifest['fixture_schema_version']}`",
        f"- Generator version: `{manifest['generator_version']}`",
        f"- Total files: `{manifest['total_files']}`",
        f"- Total bytes: `{manifest['total_bytes']}`",
        "",
    ]

    purposes = []
    for entry in manifest["entries"]:
        purpose = entry["proof_purpose"]
        if purpose not in purposes:
            purposes.append(purpose)

    for purpose in purposes:
        lines.extend(
            [
                f"## {purpose.title()}",
                "",
                "| Fixture | Kind | Expected validation | Expected behavior | Warnings | SHA-256 |",
                "| --- | --- | --- | --- | --- | --- |",
            ]
        )

        for entry in manifest["entries"]:
            if entry["proof_purpose"] != purpose:
                continue

            warnings = ", ".join(entry["expected_warnings"]) if entry["expected_warnings"] else "none"
            lines.append(
                f"| `{entry['relative_path']}` | `{entry['kind']}` | `{entry['expected_validation']}` | {entry['expected_behavior']} | {warnings} | `{entry['sha256']}` |"
            )

        lines.append("")

    lines.extend(
        [
            "## Group Validation Cases",
            "",
            "| Path | Expected validation | Expected warnings |",
            "| --- | --- | --- |",
        ]
    )
    for case in manifest["group_validation_cases"]:
        warnings = ", ".join(case["expected_warnings"]) if case["expected_warnings"] else "none"
        lines.append(f"| `{case['path']}` | `{case['expected_validation']}` | {warnings} |")

    behavior_path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def compare_stability(root: Path, manifest: dict) -> None:
    with tempfile.TemporaryDirectory(prefix="wave-relay-fixtures-") as tmp:
        tmp_root = Path(tmp) / "generated"
        second_fixtures = generate(tmp_root)
        second_manifest = manifest_for(tmp_root, second_fixtures)

    comparable_keys = ("group_validation_cases", "entries", "total_bytes", "total_files")
    for key in comparable_keys:
        if manifest[key] != second_manifest[key]:
            raise RuntimeError(f"fixture generation is nondeterministic for {key}")


def assert_close(actual: float, expected: float, tolerance: float, message: str) -> None:
    if abs(actual - expected) > tolerance:
        raise RuntimeError(f"{message}: {actual} != {expected} within {tolerance}")


def verify_stats(entry: dict, path: Path) -> None:
    expected_stats = entry.get("expected_stats")
    if not expected_stats:
        return

    actual_stats = stats_for_wav(path)
    tolerance = float(expected_stats.get("tolerance", STAT_TOLERANCE))

    for channel_index, expected_channel in enumerate(expected_stats["per_channel"]):
        actual_channel = actual_stats["per_channel"][channel_index]
        for key in ("peak_abs", "rms", "dc_offset"):
            assert_close(
                float(actual_channel[key]),
                float(expected_channel[key]),
                tolerance,
                f"{key} mismatch for {entry['relative_path']} channel {channel_index + 1}",
            )

        for key in ("clip_count", "nonzero_count"):
            if int(actual_channel[key]) != int(expected_channel[key]):
                raise RuntimeError(
                    f"{key} mismatch for {entry['relative_path']} channel {channel_index + 1}: "
                    f"{actual_channel[key]} != {expected_channel[key]}"
                )


def verify_active_windows(entry: dict, path: Path) -> None:
    windows = entry.get("active_channel_windows", [])
    if not windows:
        return

    channels = read_wav_channels(path)
    for window in windows:
        start = int(window["start_frame"])
        end = start + int(window["frame_count"])
        active_channel = int(window["active_channel"]) - 1

        for frame in range(start, end):
            active_count = 0
            for channel_index, channel_samples in enumerate(channels):
                value = abs(channel_samples[frame])
                if channel_index == active_channel:
                    if value <= STAT_TOLERANCE:
                        raise RuntimeError(
                            f"active channel is silent for {entry['relative_path']} "
                            f"CH{channel_index + 1:03d} frame {frame}"
                        )
                    active_count += 1
                elif value > STAT_TOLERANCE:
                    raise RuntimeError(
                        f"inactive channel leaked in {entry['relative_path']} "
                        f"CH{channel_index + 1:03d} frame {frame}: {value}"
                    )

            if active_count != 1:
                raise RuntimeError(f"active window did not have one active channel in {entry['relative_path']}")


def verify_alignment_markers(entry: dict, path: Path) -> None:
    markers = entry.get("alignment_markers", [])
    if not markers:
        return

    channels = read_wav_channels(path)
    expected_points = {(int(marker["channel"]) - 1, int(marker["source_frame"])) for marker in markers}

    for marker in markers:
        channel = int(marker["channel"]) - 1
        frame = int(marker["source_frame"])
        expected_amplitude = float(marker["amplitude"])
        assert_close(
            channels[channel][frame],
            expected_amplitude,
            STAT_TOLERANCE,
            f"alignment marker mismatch for {entry['relative_path']} CH{channel + 1:03d} frame {frame}",
        )

    for channel_index, channel_samples in enumerate(channels):
        for frame, value in enumerate(channel_samples):
            if (channel_index, frame) in expected_points:
                continue
            if abs(value) > STAT_TOLERANCE:
                raise RuntimeError(
                    f"unexpected nonzero sample in alignment fixture {entry['relative_path']} "
                    f"CH{channel_index + 1:03d} frame {frame}: {value}"
                )


def verify_expected_silence(entry: dict, path: Path) -> None:
    silent_channels = entry.get("expected_silent_channels", [])
    if not silent_channels:
        return

    channels = read_wav_channels(path)
    for channel in silent_channels:
        for frame, value in enumerate(channels[int(channel) - 1]):
            if abs(value) > STAT_TOLERANCE:
                raise RuntimeError(
                    f"expected silent channel has nonzero sample in {entry['relative_path']} "
                    f"CH{int(channel):03d} frame {frame}: {value}"
                )


def verify_group_cases(root: Path, manifest: dict) -> None:
    entries_by_path = {entry["relative_path"]: entry for entry in manifest["entries"]}

    for case in manifest.get("group_validation_cases", []):
        case_path = case["path"]
        members = [entry for path, entry in entries_by_path.items() if path.startswith(case_path + "/")]
        if not members:
            raise RuntimeError(f"group validation case has no files: {case_path}")

        if case["expected_validation"] == "pass":
            channels = case.get("expected_channels")
            if channels is not None and len(members) != int(channels):
                raise RuntimeError(f"{case_path} expected {channels} files, found {len(members)}")

            frames = {entry["frames"] for entry in members}
            sample_rates = {entry["sample_rate"] for entry in members}
            bit_depths = {entry["bits_per_sample"] for entry in members}
            channels_per_file = {entry["channels"] for entry in members}
            if len(frames) != 1 or len(sample_rates) != 1 or len(bit_depths) != 1 or channels_per_file != {1}:
                raise RuntimeError(f"{case_path} expected aligned mono files")
        else:
            warnings = set(case["expected_warnings"])
            if "mismatched sample count" in warnings and len({entry["frames"] for entry in members}) <= 1:
                raise RuntimeError(f"{case_path} did not contain mismatched sample counts")
            if "mixed bit depth" in warnings and len({entry["bits_per_sample"] for entry in members}) <= 1:
                raise RuntimeError(f"{case_path} did not contain mixed bit depths")
            if "mixed sample rate" in warnings and len({entry["sample_rate"] for entry in members}) <= 1:
                raise RuntimeError(f"{case_path} did not contain mixed sample rates")
            if "ambiguous filename ordering" in warnings:
                names = {Path(entry["relative_path"]).name for entry in members}
                if any(name.startswith("CH") for name in names):
                    raise RuntimeError(f"{case_path} should not use CH-prefixed filenames")

        for entry in members:
            if not (root / entry["relative_path"]).exists():
                raise RuntimeError(f"group member missing: {entry['relative_path']}")


def verify_existing(root: Path, manifest_path: Path) -> None:
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))

    if manifest.get("fixture_schema_version") != FIXTURE_SCHEMA_VERSION:
        raise RuntimeError(
            f"fixture schema mismatch: {manifest.get('fixture_schema_version')} != {FIXTURE_SCHEMA_VERSION}"
        )

    for entry in manifest["entries"]:
        path = root / entry["relative_path"]
        if not path.exists():
            raise RuntimeError(f"missing generated fixture: {entry['relative_path']}")

        actual_hash = sha256(path)
        if actual_hash != entry["sha256"]:
            raise RuntimeError(f"hash mismatch for {entry['relative_path']}: {actual_hash} != {entry['sha256']}")

        if entry["relative_path"].endswith(".wav"):
            info = wav_info(path)
            for key in ("channels", "frames", "sample_rate", "bits_per_sample"):
                if info[key] != entry[key]:
                    raise RuntimeError(f"{key} mismatch for {entry['relative_path']}: {info[key]} != {entry[key]}")

            verify_stats(entry, path)
            verify_active_windows(entry, path)
            verify_alignment_markers(entry, path)
            verify_expected_silence(entry, path)

    verify_group_cases(root, manifest)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--verify-only", action="store_true")
    args = parser.parse_args()

    project_root = args.root
    fixture_root = project_root / "tests" / "fixtures" / "generated"
    manifest_path = project_root / "docs" / "fixtures" / "generated-fixture-manifest.json"
    behavior_path = project_root / "docs" / "fixtures" / "generated-fixture-behavior.md"

    if args.verify_only:
        verify_existing(fixture_root, manifest_path)
        print(f"Verified {manifest_path.relative_to(project_root)}")
        return 0

    fixtures = generate(fixture_root)
    manifest = manifest_for(fixture_root, fixtures)
    compare_stability(fixture_root, manifest)
    write_manifest_docs(manifest, manifest_path, behavior_path)
    verify_existing(fixture_root, manifest_path)

    print(f"Generated {manifest['total_files']} fixtures under {fixture_root.relative_to(project_root)}")
    print(f"Wrote {manifest_path.relative_to(project_root)}")
    print(f"Wrote {behavior_path.relative_to(project_root)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
