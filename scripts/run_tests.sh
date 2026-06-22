#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${TMPDIR:-/tmp}/wave-relay-tests"
AUDIO_BIN="$BUILD_DIR/audio-kernel-silence-test"
CHANNEL_WALK_BIN="$BUILD_DIR/internal-test-signal-channel-walk-test"
PLAYBACK_ENGINE_BIN="$BUILD_DIR/playback-engine-one-to-one-test"
PLAYBACK_MONO_BIN="$BUILD_DIR/playback-engine-mono-downmix-test"
PLAYBACK_HEADLESS_BIN="$BUILD_DIR/playback-engine-headless-acceptance-test"
PLAYBACK_VOLUME_BIN="$BUILD_DIR/playback-engine-volume-test"
PLAYBACK_HARDENING_BIN="$BUILD_DIR/playback-engine-hardening-test"
METER_HANDOFF_BIN="$BUILD_DIR/meter-handoff-test"
DEVICE_BIN="$BUILD_DIR/device-status-model-test"
SOURCE_VALIDATION_BIN="$BUILD_DIR/source-validation-test"
PLAYBACK_PREPARATION_BIN="$BUILD_DIR/playback-preparation-test"
PLAYBACK_WORKFLOW_BIN="$BUILD_DIR/playback-workflow-state-machine-test"
METER_DISPLAY_BIN="$BUILD_DIR/meter-display-model-test"
METER_OUTPUT_SETTINGS_BIN="$BUILD_DIR/meter-output-settings-test"
ORBISONIC_SOURCE_LANE_TELEMETRY_BIN="$BUILD_DIR/orbisonic-source-lane-telemetry-test"
PLAYBACK_STATUS_BIN="$BUILD_DIR/playback-status-model-test"
METADATA_SIDECAR_BIN="$BUILD_DIR/metadata-sidecar-test"
VALIDATION_REPORT_BIN="$BUILD_DIR/validation-report-test"
JUCE_MODULE_DIR="${JUCE_MODULE_DIR:-/Users/jeremyguillory/Documents/vibecode-JUCE/modules}"

mkdir -p "$BUILD_DIR"

python3 "$ROOT/scripts/check_playback_state_graph_contract.py"
"$ROOT/scripts/generate_test_fixtures.sh"

c++ -std=c++17 -Wall -Wextra -Werror \
  "$ROOT/tests/rt/AudioKernelSilenceTest.cpp" \
  "$ROOT/Source/rt/AudioKernel.cpp" \
  "$ROOT/Source/rt/InternalTestSignal.cpp" \
  -o "$AUDIO_BIN"

c++ -std=c++17 -Wall -Wextra -Werror \
  "$ROOT/tests/rt/InternalTestSignalChannelWalkTest.cpp" \
  "$ROOT/Source/rt/AudioKernel.cpp" \
  "$ROOT/Source/rt/InternalTestSignal.cpp" \
  -o "$CHANNEL_WALK_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/rt/PlaybackEngineOneToOneTest.cpp" \
  "$ROOT/Source/rt/PlaybackEngine.cpp" \
  "$ROOT/Source/rt/MeterHandoff.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_ENGINE_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/rt/PlaybackEngineMonoDownmixTest.cpp" \
  "$ROOT/Source/rt/PlaybackEngine.cpp" \
  "$ROOT/Source/rt/MeterHandoff.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_MONO_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/rt/PlaybackEngineHeadlessAcceptanceTest.cpp" \
  "$ROOT/Source/rt/PlaybackEngine.cpp" \
  "$ROOT/Source/rt/MeterHandoff.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_HEADLESS_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/rt/PlaybackEngineVolumeTest.cpp" \
  "$ROOT/Source/rt/PlaybackEngine.cpp" \
  "$ROOT/Source/rt/MeterHandoff.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_VOLUME_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/rt/PlaybackEngineHardeningTest.cpp" \
  "$ROOT/Source/rt/PlaybackEngine.cpp" \
  "$ROOT/Source/rt/MeterHandoff.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_HARDENING_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/rt/MeterHandoffTest.cpp" \
  "$ROOT/Source/rt/PlaybackEngine.cpp" \
  "$ROOT/Source/rt/MeterHandoff.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$METER_HANDOFF_BIN"

c++ -std=c++17 -Wall -Wextra -Werror \
  "$ROOT/tests/ui/DeviceStatusModelTest.cpp" \
  "$ROOT/Source/ui/DeviceStatusModel.cpp" \
  -o "$DEVICE_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/SourceValidationTest.cpp" \
  "$ROOT/Source/ui/SourceValidation.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$SOURCE_VALIDATION_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/PlaybackPreparationTest.cpp" \
  "$ROOT/Source/ui/PlaybackPreparation.cpp" \
  "$ROOT/Source/ui/MetadataSidecar.cpp" \
  "$ROOT/Source/ui/SourceValidation.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_PREPARATION_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/PlaybackWorkflowStateMachineTest.cpp" \
  "$ROOT/Source/ui/PlaybackPreparation.cpp" \
  "$ROOT/Source/ui/MetadataSidecar.cpp" \
  "$ROOT/Source/ui/SourceValidation.cpp" \
  "$ROOT/Source/ui/PlaybackStatusModel.cpp" \
  "$ROOT/Source/rt/PlaybackEngine.cpp" \
  "$ROOT/Source/rt/MeterHandoff.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_WORKFLOW_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/MeterDisplayModelTest.cpp" \
  "$ROOT/Source/ui/MeterDisplayModel.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$METER_DISPLAY_BIN"

c++ -std=c++17 -Wall -Wextra -Werror \
  "$ROOT/tests/ui/MeterOutputSettingsTest.cpp" \
  "$ROOT/Source/ui/MeterOutputSettings.cpp" \
  -o "$METER_OUTPUT_SETTINGS_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_dsp=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/OrbisonicSourceLaneTelemetryTest.cpp" \
  "$ROOT/Source/ui/OrbisonicSourceLaneTelemetry.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_dsp.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$ORBISONIC_SOURCE_LANE_TELEMETRY_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/PlaybackStatusModelTest.cpp" \
  "$ROOT/Source/ui/PlaybackStatusModel.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$PLAYBACK_STATUS_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/MetadataSidecarTest.cpp" \
  "$ROOT/Source/ui/MetadataSidecar.cpp" \
  "$ROOT/Source/ui/PlaybackPreparation.cpp" \
  "$ROOT/Source/ui/SourceValidation.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$METADATA_SIDECAR_BIN"

xcrun clang++ -std=c++17 -Wall -Wextra -Werror \
  -DDEBUG=1 \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 \
  -DJUCE_MODULE_AVAILABLE_juce_audio_formats=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 \
  -I "$ROOT/JuceLibraryCode" \
  -I "$JUCE_MODULE_DIR" \
  "$ROOT/tests/ui/ValidationReportTest.cpp" \
  "$ROOT/Source/ui/ValidationReport.cpp" \
  "$ROOT/Source/ui/DeviceStatusModel.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_core.mm" \
  "$ROOT/JuceLibraryCode/include_juce_core_CompilationTime.cpp" \
  "$ROOT/JuceLibraryCode/include_juce_audio_basics.mm" \
  "$ROOT/JuceLibraryCode/include_juce_audio_formats.mm" \
  -framework AppKit \
  -framework Foundation \
  -framework AudioToolbox \
  -framework CoreAudio \
  -framework CoreMIDI \
  -framework Accelerate \
  -framework Security \
  -framework IOKit \
  -framework Carbon \
  -o "$VALIDATION_REPORT_BIN"

"$AUDIO_BIN"
"$CHANNEL_WALK_BIN"
"$PLAYBACK_ENGINE_BIN"
"$PLAYBACK_MONO_BIN"
"$PLAYBACK_HEADLESS_BIN"
"$PLAYBACK_VOLUME_BIN"
"$PLAYBACK_HARDENING_BIN"
"$METER_HANDOFF_BIN"
"$DEVICE_BIN"
"$SOURCE_VALIDATION_BIN" "$ROOT"
"$PLAYBACK_PREPARATION_BIN"
"$PLAYBACK_WORKFLOW_BIN" "$ROOT"
"$METER_DISPLAY_BIN"
"$METER_OUTPUT_SETTINGS_BIN"
"$ORBISONIC_SOURCE_LANE_TELEMETRY_BIN"
"$PLAYBACK_STATUS_BIN"
"$METADATA_SIDECAR_BIN" "$ROOT"
"$VALIDATION_REPORT_BIN"
"$ROOT/scripts/generate_test_fixtures.sh" --verify-only
python3 "$ROOT/scripts/check_playback_state_graph_contract.py"
