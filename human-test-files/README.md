# Wave Relay Human Test Files

Use these files with the Wave Relay app's `Open WAV file` and `Open CH### folder` controls.

## Single WAV Files

- `01-single-wav/no-sidecar/`
  - WAV files without matching sidecars.
  - Good first file: `stereo_amplitude_48k_16bit.wav`.
- `01-single-wav/with-json-sidecar/`
  - WAV plus matching JSON sidecar.
- `01-single-wav/with-xml-sidecar/`
  - WAV plus matching XML sidecar.
- `01-single-wav/with-yaml-sidecar/`
  - WAV plus matching YAML sidecar.
- `01-single-wav/missing-art-sidecar/`
  - WAV plus sidecar with a missing album-art path. The app should show a placeholder warning.
- `01-single-wav/invalid-sidecar/`
  - WAV plus invalid JSON sidecar. The app should warn, but playback routing must remain unchanged.
- `01-single-wav/unknown-fields-sidecar/`
  - WAV plus sidecar with tolerated unknown fields.

## Multi-Mono Folder

- `02-multi-mono/valid-32-channel-folder/`
  - Use `Open CH### folder` on this folder.
  - Contains `CH001.wav` through `CH032.wav`.

## Invalid Source Folders

- `03-invalid-sources/ambiguous-ordering/`
- `03-invalid-sources/mismatched-sample-count/`
- `03-invalid-sources/mixed-bit-depth/`
- `03-invalid-sources/sample-rate-mismatch/`

These should fail or warn clearly. They should not crash and should not reach playback as valid prepared sources.
