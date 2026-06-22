#pragma once

#include "../rt/MeterHandoff.h"

#include <array>
#include <cstdint>
#include <string>

namespace wave_relay::ui
{
struct SourceLaneTelemetryRecord final
{
    std::uint32_t sourceLaneID = 0;
    std::uint32_t streamID = 0;
    std::uint32_t midiChannel = 0;
    std::uint32_t primaryMappedObjectID = 0;
    std::uint32_t primaryMappedChannelID = 0;
    float rms = 0.0f;
    float peak = 0.0f;
    bool clip = false;
    std::uint64_t flags = 0;
};

struct SourceLaneTelemetryFrame final
{
    static constexpr int laneCount = 30;

    std::uint64_t sequence = 0;
    double sampleRate = 0.0;
    std::uint32_t frameCount = 0;
    std::array<SourceLaneTelemetryRecord, laneCount> records {};
};

SourceLaneTelemetryFrame makeSourceLaneTelemetryFrame (const wave_relay::rt::MeterSnapshot& snapshot,
                                                       double sampleRate,
                                                       std::uint32_t frameCount) noexcept;
std::string formatSourceLaneTelemetrySummary (const SourceLaneTelemetryFrame& frame);

class OrbisonicSourceLaneTelemetryProvider final
{
public:
    explicit OrbisonicSourceLaneTelemetryProvider (std::string registryRoot = {});
    ~OrbisonicSourceLaneTelemetryProvider();

    OrbisonicSourceLaneTelemetryProvider (const OrbisonicSourceLaneTelemetryProvider&) = delete;
    OrbisonicSourceLaneTelemetryProvider& operator= (const OrbisonicSourceLaneTelemetryProvider&) = delete;

    bool start();
    void stop() noexcept;
    bool publish (const SourceLaneTelemetryFrame& frame);

    bool isRunning() const noexcept { return running; }
    const std::string& status() const noexcept { return statusText; }
    const std::string& providerInstanceID() const noexcept { return providerID; }
    const std::string& sharedMemoryName() const noexcept { return sharedMemoryObjectName; }
    std::string registryProviderPath() const;

private:
    bool createSharedMemory();
    bool writeRegistryRecord (std::uint64_t heartbeatHostTime);
    void unlinkRegistryRecord() noexcept;

    std::string registryRootPath;
    std::string providerID;
    std::string launchID;
    std::string audioSessionID;
    std::string bootID;
    std::string sharedMemoryObjectName;
    std::string statusText = "Orbisonic telemetry: stopped";
    int sharedMemoryFd = -1;
    void* mappedAddress = nullptr;
    int lastPublishedBufferIndex = 0;
    bool running = false;
};
} // namespace wave_relay::ui
