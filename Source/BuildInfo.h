#pragma once

#include <JuceHeader.h>

#if __has_include("../Builds/MacOSX/build/generated/WaveRelayGeneratedBuildInfo.h")
#include "../Builds/MacOSX/build/generated/WaveRelayGeneratedBuildInfo.h"
#endif

#ifndef WAVE_RELAY_BUILD_NUMBER
#define WAVE_RELAY_BUILD_NUMBER "unversioned-local"
#endif

#ifndef WAVE_RELAY_BUILD_CONFIGURATION
#define WAVE_RELAY_BUILD_CONFIGURATION "Local"
#endif

namespace wave_relay::app
{
inline juce::String buildNumber()
{
    return WAVE_RELAY_BUILD_NUMBER;
}

inline juce::String buildConfiguration()
{
    return WAVE_RELAY_BUILD_CONFIGURATION;
}

inline juce::String buildLabel()
{
    return juce::String ("v") + ProjectInfo::versionString
        + " build " + buildNumber()
        + " (" + buildConfiguration() + ")";
}
} // namespace wave_relay::app
