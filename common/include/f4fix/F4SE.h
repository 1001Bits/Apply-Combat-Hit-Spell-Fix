// Minimal F4SE plugin interface declarations (independently written).
// Only the members these plugins use are declared; layouts follow the public
// F4SE plugin API for 0.6.x (OG, VR) and 0.7.x (NG/AE) loaders.
#pragma once

#include <cstdint>

namespace f4fix
{
    struct F4SEInterface
    {
        std::uint32_t f4seVersion;
        std::uint32_t runtimeVersion;
        std::uint32_t editorVersion;
        std::uint32_t isEditor;
        void*(__cdecl* QueryInterface)(std::uint32_t);
        std::uint32_t(__cdecl* GetPluginHandle)();
        std::uint32_t(__cdecl* GetReleaseIndex)();
        const void*(__cdecl* GetPluginInfo)(const char*);
        const char*(__cdecl* GetSaveFolderName)();
    };

    // F4SEPlugin_Query output (0.6.x loaders: OG 1.10.163 and VR).
    struct PluginInfo
    {
        enum : std::uint32_t
        {
            kInfoVersion = 1
        };

        std::uint32_t infoVersion;
        const char* name;
        std::uint32_t version;
    };

    // F4SEPlugin_Version export (0.7.x loaders: NG 1.10.984 and AE 1.11.x).
    struct PluginVersionData
    {
        enum : std::uint32_t
        {
            kDataVersion = 1
        };

        std::uint32_t dataVersion;
        std::uint32_t pluginVersion;
        char pluginName[256];
        char author[256];
        std::uint32_t addressIndependence;
        std::uint32_t structureIndependence;
        std::uint32_t compatibleVersions[16];
        std::uint32_t xseMinimum;
        std::uint32_t reservedNonBreaking;
        std::uint32_t reservedBreaking;
        std::uint8_t reserved[512];
    };
    static_assert(sizeof(PluginVersionData) == 1116);

    // Packed executable versions: (major << 24) | (minor << 16) | (build << 4) | sub.
    constexpr std::uint32_t PackVersion(std::uint32_t a_major, std::uint32_t a_minor, std::uint32_t a_build,
                                        std::uint32_t a_sub = 0) noexcept
    {
        return ((a_major & 0xFF) << 24) | ((a_minor & 0xFF) << 16) | ((a_build & 0xFFF) << 4) | (a_sub & 0xF);
    }

    inline constexpr std::uint32_t kRuntime_1_10_163 = PackVersion(1, 10, 163);
    inline constexpr std::uint32_t kRuntime_1_10_984 = PackVersion(1, 10, 984);
    inline constexpr std::uint32_t kRuntime_1_11_191 = PackVersion(1, 11, 191);
    inline constexpr std::uint32_t kRuntime_1_11_221 = PackVersion(1, 11, 221);
    inline constexpr std::uint32_t kRuntime_1_11_240 = PackVersion(1, 11, 240);
    // F4SEVR reports the legacy flat value 1.10.138 to plugins; the executable itself is VR 1.2.72.
    inline constexpr std::uint32_t kRuntime_VR_Reported = PackVersion(1, 10, 138);
    inline constexpr std::uint32_t kRuntime_VR_1_2_72 = PackVersion(1, 2, 72);
} // namespace f4fix
