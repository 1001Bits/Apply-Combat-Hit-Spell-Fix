#include "f4fix/Runtime.h"

#include "f4fix/F4SE.h"

#include <windows.h>

#include <cwchar>

namespace f4fix
{
    namespace
    {
        std::uintptr_t g_imageBase = 0;
        std::size_t g_imageSize = 0;
    } // namespace

    bool IsVRExecutable() noexcept
    {
        wchar_t path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
        {
            return false;
        }
        const wchar_t* file = wcsrchr(path, L'\\');
        file = file ? file + 1 : path;
        return _wcsicmp(file, L"Fallout4VR.exe") == 0;
    }

    Runtime IdentifyRuntime(std::uint32_t a_reportedVersion) noexcept
    {
        if (IsVRExecutable())
        {
            switch (a_reportedVersion)
            {
            case kRuntime_VR_Reported:
            case kRuntime_VR_1_2_72:
            case kRuntime_VR_1_2_72 | 2u:
                return Runtime::kVR_1_2_72;
            default:
                return Runtime::kUnknown;
            }
        }

        switch (a_reportedVersion)
        {
        case kRuntime_1_10_163:
            return Runtime::kOG_1_10_163;
        case kRuntime_1_10_984:
            return Runtime::kNG_1_10_984;
        case kRuntime_1_11_191:
            return Runtime::kAE_1_11_191;
        case kRuntime_1_11_221:
            return Runtime::kAE_1_11_221;
        case kRuntime_1_11_240:
            return Runtime::kAE_1_11_240;
        default:
            return Runtime::kUnknown;
        }
    }

    const char* RuntimeName(Runtime a_runtime) noexcept
    {
        switch (a_runtime)
        {
        case Runtime::kOG_1_10_163:
            return "Fallout 4 1.10.163";
        case Runtime::kNG_1_10_984:
            return "Fallout 4 1.10.984";
        case Runtime::kAE_1_11_191:
            return "Fallout 4 1.11.191";
        case Runtime::kAE_1_11_221:
            return "Fallout 4 1.11.221";
        case Runtime::kAE_1_11_240:
            return "Fallout 4 1.11.240";
        case Runtime::kVR_1_2_72:
            return "Fallout 4 VR 1.2.72";
        default:
            return "unsupported runtime";
        }
    }

    bool InitImage() noexcept
    {
        const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        if (!base)
        {
            return false;
        }
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        {
            return false;
        }
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + static_cast<std::uintptr_t>(dos->e_lfanew));
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        {
            return false;
        }
        g_imageBase = base;
        g_imageSize = nt->OptionalHeader.SizeOfImage;
        return true;
    }

    std::uintptr_t ImageBase() noexcept
    {
        return g_imageBase;
    }

    std::size_t ImageSize() noexcept
    {
        return g_imageSize;
    }

    bool IsImageRange(std::uint32_t a_rva, std::size_t a_size) noexcept
    {
        return g_imageBase != 0 && static_cast<std::size_t>(a_rva) <= g_imageSize &&
               a_size <= g_imageSize - static_cast<std::size_t>(a_rva);
    }
} // namespace f4fix
