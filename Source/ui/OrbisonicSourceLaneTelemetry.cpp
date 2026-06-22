#include "OrbisonicSourceLaneTelemetry.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <unistd.h>
#include <mach/mach_time.h>

namespace wave_relay::ui
{
namespace
{
constexpr std::uint64_t segmentMagic = 0x4f54454c454d3100ULL;
constexpr std::uint64_t frameMagic = 0x4f544652414d3100ULL;
constexpr std::uint64_t footerMagic = 0x4f54464f4f543100ULL;
constexpr std::uint16_t abiMajor = 1;
constexpr std::uint16_t abiMinor = 0;
constexpr std::uint32_t sourceLaneSlotType = 101;
constexpr std::uint64_t sourceLaneCapabilityBit = 1ULL << 5;
constexpr std::uint64_t estimatedPayloadFlag = 1ULL << 1;
constexpr int segmentHeaderBytes = 256;
constexpr int frameEnvelopeBytes = 128;
constexpr int frameFooterBytes = 64;
constexpr int sourceLaneRecordBytes = 48;
constexpr int sourceLaneRecordCapacity = SourceLaneTelemetryFrame::laneCount;
constexpr int sourceLanePayloadBytes = sourceLaneRecordCapacity * sourceLaneRecordBytes;
constexpr int bufferCount = 3;
constexpr int slotPublishedCommitOffset = 64;
constexpr int slotPublishedHostTimeOffset = 72;
constexpr int slotWriterHeartbeatOffset = 96;
constexpr int slotOffset = 512;
constexpr int perBufferBytes = frameEnvelopeBytes + sourceLanePayloadBytes + frameFooterBytes;
constexpr int slotByteSize = bufferCount * perBufferBytes;
constexpr int segmentByteSize = 64 * ((slotOffset + slotByteSize + 63) / 64);

std::uint64_t fnv1a64 (const std::string& text) noexcept
{
    std::uint64_t hash = 14695981039346656037ULL;

    for (const auto c : text)
    {
        hash ^= static_cast<unsigned char> (c);
        hash *= 1099511628211ULL;
    }

    return hash;
}

std::uint64_t hashParts (std::initializer_list<std::string> parts)
{
    std::string joined;

    for (const auto& part : parts)
    {
        joined += part;
        joined += '\0';
    }

    return fnv1a64 (joined);
}

std::uint64_t hostTimeNow() noexcept
{
    return mach_absolute_time();
}

std::string currentBootID()
{
    timeval bootTime {};
    auto size = sizeof (bootTime);

    if (sysctlbyname ("kern.boottime", &bootTime, &size, nullptr, 0) == 0)
        return "darwin-boot-" + std::to_string (bootTime.tv_sec) + "-" + std::to_string (bootTime.tv_usec);

    return "darwin-boot-unknown";
}

std::string randomID()
{
    std::random_device random;
    std::ostringstream out;
    out << std::hex << std::setfill ('0');

    for (int i = 0; i < 4; ++i)
        out << std::setw (8) << random();

    return out.str();
}

std::string defaultRegistryRoot()
{
    if (const auto* home = std::getenv ("HOME"))
        return std::string (home) + "/Library/Caches/Orbisonic/Telemetry/registry-v1";

    return "/tmp/Orbisonic/Telemetry/registry-v1";
}

std::string jsonEscape (const std::string& text)
{
    std::string escaped;

    for (const auto c : text)
    {
        switch (c)
        {
            case '\\': escaped += "\\\\"; break;
            case '"': escaped += "\\\""; break;
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            default: escaped += c; break;
        }
    }

    return escaped;
}

template <typename Value>
void writeValue (void* base, int offset, Value value) noexcept
{
    std::memcpy (static_cast<char*> (base) + offset, &value, sizeof (Value));
}

void atomicStoreU64 (void* base, int offset, std::uint64_t value) noexcept
{
    auto* pointer = reinterpret_cast<std::uint64_t*> (static_cast<char*> (base) + offset);
    __atomic_store_n (pointer, value, __ATOMIC_RELEASE);
}

std::uint64_t packCommit (std::uint64_t sequence, int bufferIndex) noexcept
{
    return (sequence << 8) | static_cast<std::uint64_t> (bufferIndex & 0xff);
}

float finiteClamp01 (float value) noexcept
{
    if (! std::isfinite (value))
        return 0.0f;

    return std::clamp (value, 0.0f, 1.0f);
}

bool ensureDirectoryPrivate (const std::string& path) noexcept
{
    if (path.empty())
        return false;

    std::string current;
    auto index = size_t { 0 };

    if (path.front() == '/')
    {
        current = "/";
        index = 1;
    }

    while (index <= path.size())
    {
        const auto nextSlash = path.find ('/', index);
        const auto end = nextSlash == std::string::npos ? path.size() : nextSlash;

        if (end > index)
        {
            if (! current.empty() && current.back() != '/')
                current += '/';

            current += path.substr (index, end - index);

            if (::mkdir (current.c_str(), 0700) != 0 && errno != EEXIST)
                return false;
        }

        if (nextSlash == std::string::npos)
            break;

        index = nextSlash + 1;
    }

    ::chmod (path.c_str(), 0700);
    return true;
}

std::string providerDirectoryPath (const std::string& registryRootPath)
{
    return registryRootPath + "/providers";
}

std::string registryTempPath (const std::string& providersPath, const std::string& providerID)
{
    return providersPath + "/." + providerID + ".json.tmp";
}
} // namespace

SourceLaneTelemetryFrame makeSourceLaneTelemetryFrame (const wave_relay::rt::MeterSnapshot& snapshot,
                                                       double sampleRate,
                                                       std::uint32_t frameCount) noexcept
{
    SourceLaneTelemetryFrame frame;
    frame.sequence = snapshot.sequence;
    frame.sampleRate = sampleRate > 0.0 ? sampleRate : 0.0;
    frame.frameCount = frameCount;

    for (int index = 0; index < SourceLaneTelemetryFrame::laneCount; ++index)
    {
        auto& record = frame.records[static_cast<size_t> (index)];
        record.sourceLaneID = static_cast<std::uint32_t> (index + 1);
        record.rms = finiteClamp01 (snapshot.sourceRms[static_cast<size_t> (index)]);
        record.peak = finiteClamp01 (std::max (snapshot.sourcePeaks[static_cast<size_t> (index)], record.rms));
        record.clip = snapshot.sourceClipCounts[static_cast<size_t> (index)] > 0;
    }

    return frame;
}

std::string formatSourceLaneTelemetrySummary (const SourceLaneTelemetryFrame& frame)
{
    int active = 0;
    int clipped = 0;

    for (const auto& record : frame.records)
    {
        if (record.rms > 0.0f || record.peak > 0.0f)
            ++active;

        if (record.clip)
            ++clipped;
    }

    return "Orbisonic sourceLaneMeters: CH001-CH030, active="
        + std::to_string (active)
        + ", clipped="
        + std::to_string (clipped)
        + ", sequence="
        + std::to_string (frame.sequence);
}

OrbisonicSourceLaneTelemetryProvider::OrbisonicSourceLaneTelemetryProvider (std::string registryRoot)
    : registryRootPath (registryRoot.empty() ? defaultRegistryRoot() : std::move (registryRoot)),
      providerID ("wave-relay-" + randomID()),
      launchID (randomID()),
      audioSessionID (randomID()),
      bootID (currentBootID())
{
    const auto hash = hashParts ({ "orbisonic.telemetry", bootID, providerID, "1" });
    std::ostringstream name;
    name << "/orbtelem." << abiMajor << "." << std::hex << std::setfill ('0') << std::setw (12)
         << (hash & 0xffffffffffffULL);
    sharedMemoryObjectName = name.str();
}

OrbisonicSourceLaneTelemetryProvider::~OrbisonicSourceLaneTelemetryProvider()
{
    stop();
}

bool OrbisonicSourceLaneTelemetryProvider::start()
{
    if (running)
        return true;

    if (! createSharedMemory())
        return false;

    running = writeRegistryRecord (hostTimeNow());
    statusText = running
        ? "Orbisonic telemetry: publishing sourceLaneMeters CH001-CH030"
        : "Orbisonic telemetry: registry write failed";
    return running;
}

void OrbisonicSourceLaneTelemetryProvider::stop() noexcept
{
    unlinkRegistryRecord();

    if (mappedAddress != nullptr)
    {
        munmap (mappedAddress, segmentByteSize);
        mappedAddress = nullptr;
    }

    if (sharedMemoryFd >= 0)
    {
        close (sharedMemoryFd);
        sharedMemoryFd = -1;
    }

    if (! sharedMemoryObjectName.empty())
        shm_unlink (sharedMemoryObjectName.c_str());

    running = false;
    statusText = "Orbisonic telemetry: stopped";
}

bool OrbisonicSourceLaneTelemetryProvider::publish (const SourceLaneTelemetryFrame& frame)
{
    if (! running && ! start())
        return false;

    const auto producerHostTime = hostTimeNow();
    const auto nextIndex = (lastPublishedBufferIndex + 1) % bufferCount;
    const auto bufferOffset = slotOffset + nextIndex * perBufferBytes;
    const auto payloadOffset = bufferOffset + frameEnvelopeBytes;
    auto* const base = static_cast<char*> (mappedAddress);

    std::memset (base + payloadOffset, 0, sourceLanePayloadBytes);

    for (int index = 0; index < SourceLaneTelemetryFrame::laneCount; ++index)
    {
        const auto& record = frame.records[static_cast<size_t> (index)];
        const auto offset = payloadOffset + index * sourceLaneRecordBytes;
        writeValue<std::uint32_t> (base, offset + 0, record.sourceLaneID);
        writeValue<std::uint32_t> (base, offset + 4, record.streamID);
        writeValue<std::uint32_t> (base, offset + 8, record.midiChannel);
        writeValue<std::uint32_t> (base, offset + 12, record.primaryMappedObjectID);
        writeValue<std::uint32_t> (base, offset + 16, record.primaryMappedChannelID);
        writeValue<float> (base, offset + 20, finiteClamp01 (record.rms));
        writeValue<float> (base, offset + 24, finiteClamp01 (std::max (record.peak, record.rms)));
        writeValue<std::uint8_t> (base, offset + 28, record.clip ? 1 : 0);
        writeValue<std::uint64_t> (base, offset + 32, record.flags);
    }

    writeValue<std::uint64_t> (base, bufferOffset + 0, frameMagic);
    writeValue<std::uint32_t> (base, bufferOffset + 8, frameEnvelopeBytes);
    writeValue<std::uint16_t> (base, bufferOffset + 12, abiMajor);
    writeValue<std::uint16_t> (base, bufferOffset + 14, abiMinor);
    writeValue<std::uint64_t> (base, bufferOffset + 16, frame.sequence);
    writeValue<std::uint64_t> (base, bufferOffset + 24, producerHostTime);
    writeValue<std::int64_t> (base, bufferOffset + 32, 0);
    writeValue<double> (base, bufferOffset + 40, frame.sampleRate);
    writeValue<std::uint32_t> (base, bufferOffset + 48, frame.frameCount);
    writeValue<std::uint32_t> (base, bufferOffset + 52, sourceLanePayloadBytes);
    writeValue<std::uint32_t> (base, bufferOffset + 56, SourceLaneTelemetryFrame::laneCount);
    writeValue<std::uint32_t> (base, bufferOffset + 60, sourceLaneRecordCapacity);
    writeValue<std::uint32_t> (base, bufferOffset + 64, sourceLaneRecordBytes);
    writeValue<std::uint64_t> (base, bufferOffset + 72, estimatedPayloadFlag);

    const auto footerOffset = bufferOffset + frameEnvelopeBytes + sourceLanePayloadBytes;
    writeValue<std::uint64_t> (base, footerOffset + 0, frame.sequence);
    writeValue<std::uint32_t> (base, footerOffset + 8, sourceLanePayloadBytes);
    writeValue<std::uint64_t> (base, footerOffset + 16, footerMagic);

    lastPublishedBufferIndex = nextIndex;
    atomicStoreU64 (base, segmentHeaderBytes + slotPublishedCommitOffset, packCommit (frame.sequence, nextIndex));
    atomicStoreU64 (base, segmentHeaderBytes + slotPublishedHostTimeOffset, producerHostTime);
    atomicStoreU64 (base, segmentHeaderBytes + slotWriterHeartbeatOffset, producerHostTime);
    writeRegistryRecord (producerHostTime);
    statusText = formatSourceLaneTelemetrySummary (frame);
    return true;
}

std::string OrbisonicSourceLaneTelemetryProvider::registryProviderPath() const
{
    return registryRootPath + "/providers/" + providerID + ".json";
}

bool OrbisonicSourceLaneTelemetryProvider::createSharedMemory()
{
    sharedMemoryFd = shm_open (sharedMemoryObjectName.c_str(), O_CREAT | O_RDWR, 0600);
    if (sharedMemoryFd < 0)
    {
        statusText = "Orbisonic telemetry: shm_open failed";
        return false;
    }

    if (ftruncate (sharedMemoryFd, segmentByteSize) != 0)
    {
        statusText = "Orbisonic telemetry: ftruncate failed";
        return false;
    }

    mappedAddress = mmap (nullptr, segmentByteSize, PROT_READ | PROT_WRITE, MAP_SHARED, sharedMemoryFd, 0);
    if (mappedAddress == MAP_FAILED)
    {
        mappedAddress = nullptr;
        statusText = "Orbisonic telemetry: mmap failed";
        return false;
    }

    std::memset (mappedAddress, 0, segmentByteSize);
    const auto providerHash = hashParts ({ "orbisonic.telemetry", bootID, providerID, "1" });
    const auto logicalHash = hashParts ({ "orbisonic.telemetry", "com.sonicsphere.waverelay", "wave-relay" });
    const auto bootHash = hashParts ({ bootID });
    const auto createdHostTime = hostTimeNow();
    auto* const base = static_cast<char*> (mappedAddress);

    writeValue<std::uint64_t> (base, 0, segmentMagic);
    writeValue<std::uint16_t> (base, 8, abiMajor);
    writeValue<std::uint16_t> (base, 10, abiMinor);
    writeValue<std::uint32_t> (base, 12, segmentHeaderBytes);
    writeValue<std::uint64_t> (base, 16, segmentByteSize);
    writeValue<std::uint32_t> (base, 24, 1);
    writeValue<std::uint64_t> (base, 32, 1);
    writeValue<std::uint64_t> (base, 40, 1);
    writeValue<std::uint64_t> (base, 48, providerHash);
    writeValue<std::uint64_t> (base, 56, logicalHash);
    writeValue<std::uint64_t> (base, 64, bootHash);
    writeValue<std::uint32_t> (base, 72, static_cast<std::uint32_t> (getpid()));
    writeValue<std::uint64_t> (base, 80, 1);
    writeValue<std::uint64_t> (base, 88, createdHostTime);
    writeValue<std::uint64_t> (base, 96, sourceLaneCapabilityBit);
    writeValue<std::uint32_t> (base, 104, 1);

    const auto directoryOffset = segmentHeaderBytes;
    writeValue<std::uint32_t> (base, directoryOffset + 0, sourceLaneSlotType);
    writeValue<std::uint16_t> (base, directoryOffset + 4, abiMajor);
    writeValue<std::uint16_t> (base, directoryOffset + 6, abiMinor);
    writeValue<std::uint64_t> (base, directoryOffset + 8, slotOffset);
    writeValue<std::uint64_t> (base, directoryOffset + 16, slotByteSize);
    writeValue<std::uint32_t> (base, directoryOffset + 24, bufferCount);
    writeValue<std::uint32_t> (base, directoryOffset + 28, sourceLaneRecordCapacity);
    writeValue<std::uint32_t> (base, directoryOffset + 32, sourceLaneRecordBytes);
    writeValue<std::uint32_t> (base, directoryOffset + 36, sourceLanePayloadBytes);
    writeValue<std::uint64_t> (base, directoryOffset + 48, sourceLaneCapabilityBit);

    lastPublishedBufferIndex = 0;
    return true;
}

bool OrbisonicSourceLaneTelemetryProvider::writeRegistryRecord (std::uint64_t heartbeatHostTime)
{
    try
    {
        const auto providers = providerDirectoryPath (registryRootPath);

        if (! ensureDirectoryPrivate (providers))
            return false;

        const auto finalPath = registryProviderPath();
        const auto tempPath = registryTempPath (providers, providerID);
        std::ofstream out (tempPath);
        out << "{\n"
            << "  \"appID\" : \"com.sonicsphere.waverelay\",\n"
            << "  \"appName\" : \"Wave Relay\",\n"
            << "  \"audioSessionID\" : \"" << jsonEscape (audioSessionID) << "\",\n"
            << "  \"bootID\" : \"" << jsonEscape (bootID) << "\",\n"
            << "  \"capabilityBits\" : " << sourceLaneCapabilityBit << ",\n"
            << "  \"createdHostTime\" : " << heartbeatHostTime << ",\n"
            << "  \"familyID\" : \"orbisonic.telemetry\",\n"
            << "  \"generation\" : 1,\n"
            << "  \"humanRouteLabel\" : \"Wave Relay source lanes\",\n"
            << "  \"humanSourceLabel\" : \"sourceLaneMeters CH001-CH030\",\n"
            << "  \"lastHeartbeatHostTime\" : " << heartbeatHostTime << ",\n"
            << "  \"launchID\" : \"" << jsonEscape (launchID) << "\",\n"
            << "  \"logicalProviderID\" : \"wave-relay\",\n"
            << "  \"processID\" : " << getpid() << ",\n"
            << "  \"providerInstanceID\" : \"" << jsonEscape (providerID) << "\",\n"
            << "  \"schemaMajor\" : " << abiMajor << ",\n"
            << "  \"schemaMinor\" : " << abiMinor << ",\n"
            << "  \"segmentByteSize\" : " << segmentByteSize << ",\n"
            << "  \"sharedMemoryName\" : \"" << jsonEscape (sharedMemoryObjectName) << "\",\n"
            << "  \"slotSummary\" : [\n"
            << "    {\n"
            << "      \"recordCapacity\" : " << sourceLaneRecordCapacity << ",\n"
            << "      \"recordStride\" : " << sourceLaneRecordBytes << ",\n"
            << "      \"schemaMajor\" : " << abiMajor << ",\n"
            << "      \"schemaMinor\" : " << abiMinor << ",\n"
            << "      \"slotName\" : \"sourceLaneMeters\",\n"
            << "      \"slotTypeRawValue\" : " << sourceLaneSlotType << "\n"
            << "    }\n"
            << "  ]\n"
            << "}\n";
        out.close();

        if (! out)
            return false;

        chmod (tempPath.c_str(), 0600);
        if (::rename (tempPath.c_str(), finalPath.c_str()) != 0)
            return false;

        chmod (finalPath.c_str(), 0600);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

void OrbisonicSourceLaneTelemetryProvider::unlinkRegistryRecord() noexcept
{
    ::unlink (registryProviderPath().c_str());
}
} // namespace wave_relay::ui
