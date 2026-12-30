#pragma once

#include "f4fix/F4SE.h"
#include "f4fix/Runtime.h"

#include <cstdint>

namespace f4fix
{
    struct Context
    {
        const F4SEInterface* f4se;
        Runtime runtime;
    };

    // Implemented by each plugin. Must verify its byte windows before patching and return
    // false (leaving the game untouched) when anything does not match.
    using InstallFunction = bool (*)(const Context&) noexcept;

    namespace detail
    {
        bool Query(const char* a_name, std::uint32_t a_version, RuntimeMask a_runtimes, const F4SEInterface* a_f4se,
                   PluginInfo* a_info) noexcept;
        bool Load(const char* a_name, std::uint32_t a_version, RuntimeMask a_runtimes, const F4SEInterface* a_f4se,
                  InstallFunction a_install) noexcept;
    } // namespace detail
} // namespace f4fix

#define F4FIX_PACK_PLUGIN_VERSION(a_major, a_minor, a_patch) \
    ((static_cast<std::uint32_t>(a_major) << 24) | (static_cast<std::uint32_t>(a_minor) << 16) | \
     (static_cast<std::uint32_t>(a_patch) << 4))

// Defines the three F4SE exports. F4SEPlugin_Version serves the 0.7.x loaders (NG and AE) and lists
// the compatible runtimes given after a_runtimes (0-terminated); F4SEPlugin_Query serves the 0.6.x
// loaders (OG and VR). Query and Load both refuse any runtime outside a_runtimes.
#define F4FIX_DEFINE_PLUGIN_EXPORTS(a_name, a_major, a_minor, a_patch, a_install, a_runtimes, ...)              \
    extern "C" __declspec(dllexport) f4fix::PluginVersionData F4SEPlugin_Version = {                              \
        f4fix::PluginVersionData::kDataVersion,                                                                   \
        F4FIX_PACK_PLUGIN_VERSION(a_major, a_minor, a_patch),                                                     \
        a_name,                                                                                                   \
        "Skyrim Fix Ports F4",                                                                                    \
        0,                                                                                                        \
        0,                                                                                                        \
        {__VA_ARGS__},                                                                                            \
        0,                                                                                                        \
        0,                                                                                                        \
        0,                                                                                                        \
        {}};                                                                                                      \
    extern "C" __declspec(dllexport) bool __cdecl F4SEPlugin_Query(const f4fix::F4SEInterface* a_f4se,           \
                                                                   f4fix::PluginInfo* a_info) noexcept            \
    {                                                                                                             \
        return f4fix::detail::Query(a_name, F4FIX_PACK_PLUGIN_VERSION(a_major, a_minor, a_patch), a_runtimes,    \
                                    a_f4se, a_info);                                                              \
    }                                                                                                             \
    extern "C" __declspec(dllexport) bool __cdecl F4SEPlugin_Load(const f4fix::F4SEInterface* a_f4se) noexcept   \
    {                                                                                                             \
        return f4fix::detail::Load(a_name, F4FIX_PACK_PLUGIN_VERSION(a_major, a_minor, a_patch), a_runtimes,     \
                                   a_f4se, a_install);                                                            \
    }

// Every supported runtime: flat Fallout 4 (OG, NG, AE) and Fallout 4 VR.
#define F4FIX_DEFINE_PLUGIN(a_name, a_major, a_minor, a_patch, a_install)                                         \
    F4FIX_DEFINE_PLUGIN_EXPORTS(a_name, a_major, a_minor, a_patch, a_install, f4fix::kAllRuntimes,               \
                                f4fix::kRuntime_1_10_984, f4fix::kRuntime_1_11_191, f4fix::kRuntime_1_11_221,     \
                                f4fix::kRuntime_1_11_240, 0)

// Fallout 4 VR only. The 0.7.x loaders find no compatible runtime in the version data and skip the
// plugin; the OG loader's Query is refused; F4SEVR loads it.
#define F4FIX_DEFINE_VR_PLUGIN(a_name, a_major, a_minor, a_patch, a_install) \
    F4FIX_DEFINE_PLUGIN_EXPORTS(a_name, a_major, a_minor, a_patch, a_install, f4fix::kVROnly, 0)
