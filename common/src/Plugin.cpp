#include "f4fix/Plugin.h"

#include "f4fix/Ini.h"
#include "f4fix/Log.h"

#include <windows.h>

#include <cstddef>

namespace f4fix::detail
{
    namespace
    {
        void WidenName(const char* a_name, wchar_t (&a_out)[128]) noexcept
        {
            std::size_t i = 0;
            for (; a_name && a_name[i] && i + 1 < 128; ++i)
            {
                a_out[i] = static_cast<wchar_t>(static_cast<unsigned char>(a_name[i]));
            }
            a_out[i] = L'\0';
        }
    } // namespace

    bool Query(const char* a_name, std::uint32_t a_version, RuntimeMask a_runtimes, const F4SEInterface* a_f4se,
               PluginInfo* a_info) noexcept
    {
        if (a_info)
        {
            a_info->infoVersion = PluginInfo::kInfoVersion;
            a_info->name = a_name;
            a_info->version = a_version;
        }
        if (!a_f4se || !a_info || a_f4se->isEditor != 0)
        {
            return false;
        }
        return Accepts(a_runtimes, IdentifyRuntime(a_f4se->runtimeVersion));
    }

    bool Load(const char* a_name, std::uint32_t a_version, RuntimeMask a_runtimes, const F4SEInterface* a_f4se,
              InstallFunction a_install) noexcept
    {
        if (!a_f4se || a_f4se->isEditor != 0 || !a_install)
        {
            return false;
        }

        wchar_t wideName[128]{};
        WidenName(a_name, wideName);
        OpenLog(wideName);
        Log("%s %u.%u.%u", a_name, (a_version >> 24) & 0xFF, (a_version >> 16) & 0xFF, (a_version >> 4) & 0xFFF);

        const std::uint32_t reported = a_f4se->runtimeVersion;
        const Runtime runtime = IdentifyRuntime(reported);
        Log("F4SE %08X reports runtime %u.%u.%u.%u; executable: %s", a_f4se->f4seVersion, (reported >> 24) & 0xFF,
            (reported >> 16) & 0xFF, (reported >> 4) & 0xFFF, reported & 0xF,
            IsVRExecutable() ? "Fallout4VR.exe" : "Fallout4.exe");
        if (!Settings().GetBool(L"General", L"bEnabled", true))
        {
            // Not a failure: F4SE 0.7.x treats a false return as a plugin that failed to load and asks the player
            // to exit the game.
            Log("Disabled in the INI (bEnabled=0). Nothing is installed; the game runs unchanged.");
            return true;
        }
        if (runtime == Runtime::kUnknown)
        {
            Log("Unsupported runtime. The plugin stays inactive.");
            return false;
        }
        if (!Accepts(a_runtimes, runtime))
        {
            Log("This plugin does not support %s%s. The plugin stays inactive.", RuntimeName(runtime),
                a_runtimes == kVROnly ? " (it is for Fallout 4 VR only)" : "");
            return false;
        }
        if (!InitImage())
        {
            Log("Could not read the executable image headers. The plugin stays inactive.");
            return false;
        }
        Log("Runtime profile: %s, image base %p, size 0x%zX", RuntimeName(runtime),
            reinterpret_cast<void*>(ImageBase()), ImageSize());

        const Context context{a_f4se, runtime};
        const bool installed = a_install(context);
        Log(installed ? "Installed." : "Not installed. The game runs unchanged.");
        return installed;
    }
} // namespace f4fix::detail
