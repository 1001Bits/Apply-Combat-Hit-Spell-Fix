#include "f4fix/Patch.h"

#include "f4fix/Log.h"
#include "f4fix/Runtime.h"

#include <MinHook.h>
#include <windows.h>

#include <cstring>

namespace f4fix
{
    namespace
    {
        constexpr std::size_t kIslandSize = 16;
        constexpr std::size_t kIslandRegionSize = 0x1000;
        constexpr std::uintptr_t kRel32Reach = 0x7FF00000;

        SRWLOCK g_patchLock = SRWLOCK_INIT;
        std::uint8_t* g_islandRegion = nullptr;
        std::size_t g_islandUsed = 0;
        bool g_minHookReady = false;

        bool WithinRel32(std::uintptr_t a_from, std::uintptr_t a_to) noexcept
        {
            const auto delta = static_cast<std::int64_t>(a_to) - static_cast<std::int64_t>(a_from);
            return delta >= INT32_MIN && delta <= INT32_MAX;
        }

        std::uint8_t* TryAllocateAt(std::uintptr_t a_address) noexcept
        {
            return static_cast<std::uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(a_address), kIslandRegionSize,
                                                           MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
        }

        // Finds free memory that every call site in the image can reach with rel32.
        std::uint8_t* AllocateIslandRegion() noexcept
        {
            SYSTEM_INFO system{};
            GetSystemInfo(&system);
            const std::uintptr_t granularity = system.dwAllocationGranularity;
            const std::uintptr_t imageBase = ImageBase();
            const std::uintptr_t imageEnd = imageBase + ImageSize();
            const std::uintptr_t lowest = imageEnd > kRel32Reach ? imageEnd - kRel32Reach : granularity;
            const std::uintptr_t highest = imageBase + kRel32Reach - kIslandRegionSize;

            // Below the image.
            std::uintptr_t cursor = (imageBase - granularity) & ~(granularity - 1);
            while (cursor > lowest)
            {
                MEMORY_BASIC_INFORMATION info{};
                if (VirtualQuery(reinterpret_cast<void*>(cursor), &info, sizeof(info)) != sizeof(info))
                {
                    break;
                }
                if (info.State == MEM_FREE)
                {
                    if (auto* region = TryAllocateAt(cursor))
                    {
                        return region;
                    }
                }
                const auto allocationBase = reinterpret_cast<std::uintptr_t>(info.AllocationBase);
                const std::uintptr_t next = (info.State == MEM_FREE ? cursor : allocationBase) - granularity;
                if (next >= cursor)
                {
                    break;
                }
                cursor = next & ~(granularity - 1);
            }

            // Above the image.
            cursor = (imageEnd + granularity - 1) & ~(granularity - 1);
            while (cursor < highest)
            {
                MEMORY_BASIC_INFORMATION info{};
                if (VirtualQuery(reinterpret_cast<void*>(cursor), &info, sizeof(info)) != sizeof(info))
                {
                    break;
                }
                if (info.State == MEM_FREE)
                {
                    if (auto* region = TryAllocateAt(cursor))
                    {
                        return region;
                    }
                }
                const std::uintptr_t next = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
                if (next <= cursor)
                {
                    break;
                }
                cursor = (next + granularity - 1) & ~(granularity - 1);
            }
            return nullptr;
        }

        std::uint8_t* AllocateIsland() noexcept
        {
            if (!g_islandRegion)
            {
                g_islandRegion = AllocateIslandRegion();
                g_islandUsed = 0;
                if (!g_islandRegion)
                {
                    return nullptr;
                }
            }
            if (g_islandUsed + kIslandSize > kIslandRegionSize)
            {
                return nullptr;
            }
            std::uint8_t* island = g_islandRegion + g_islandUsed;
            g_islandUsed += kIslandSize;
            return island;
        }

        void EncodeAbsoluteJump(std::uint8_t (&a_code)[14], const void* a_target) noexcept
        {
            a_code[0] = 0xFF;  // jmp qword ptr [rip+0]
            a_code[1] = 0x25;
            a_code[2] = 0x00;
            a_code[3] = 0x00;
            a_code[4] = 0x00;
            a_code[5] = 0x00;
            const auto target = reinterpret_cast<std::uint64_t>(a_target);
            std::memcpy(a_code + 6, &target, sizeof(target));
        }
    } // namespace

    bool WriteCode(std::uintptr_t a_address, const void* a_bytes, std::size_t a_size) noexcept
    {
        DWORD oldProtect = 0;
        if (!VirtualProtect(reinterpret_cast<void*>(a_address), a_size, PAGE_EXECUTE_READWRITE, &oldProtect))
        {
            return false;
        }
        std::memcpy(reinterpret_cast<void*>(a_address), a_bytes, a_size);
        DWORD unused = 0;
        VirtualProtect(reinterpret_cast<void*>(a_address), a_size, oldProtect, &unused);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(a_address), a_size);
        return true;
    }

    bool WriteAbsoluteJump(std::uintptr_t a_address, const void* a_target) noexcept
    {
        std::uint8_t code[14]{};
        EncodeAbsoluteJump(code, a_target);
        AcquireSRWLockExclusive(&g_patchLock);
        const bool written = WriteCode(a_address, code, sizeof(code));
        ReleaseSRWLockExclusive(&g_patchLock);
        return written;
    }

    bool RedirectCall(std::uintptr_t a_callSite, const void* a_target, std::uintptr_t* a_previous) noexcept
    {
        const auto* site = reinterpret_cast<const std::uint8_t*>(a_callSite);
        if (site[0] != 0xE8)
        {
            Log("  RedirectCall: no rel32 call at %p", reinterpret_cast<void*>(a_callSite));
            return false;
        }
        std::int32_t displacement = 0;
        std::memcpy(&displacement, site + 1, sizeof(displacement));
        const std::uintptr_t previous = a_callSite + 5 + static_cast<std::intptr_t>(displacement);

        AcquireSRWLockExclusive(&g_patchLock);
        std::uint8_t* island = AllocateIsland();
        bool ok = island != nullptr && WithinRel32(a_callSite + 5, reinterpret_cast<std::uintptr_t>(island));
        if (ok)
        {
            std::uint8_t code[14]{};
            EncodeAbsoluteJump(code, a_target);
            ok = WriteCode(reinterpret_cast<std::uintptr_t>(island), code, sizeof(code));
        }
        if (ok)
        {
            const auto rel = static_cast<std::int32_t>(reinterpret_cast<std::intptr_t>(island) -
                                                       static_cast<std::intptr_t>(a_callSite + 5));
            std::uint8_t call[5]{0xE8};
            std::memcpy(call + 1, &rel, sizeof(rel));
            ok = WriteCode(a_callSite, call, sizeof(call));
        }
        ReleaseSRWLockExclusive(&g_patchLock);

        if (!ok)
        {
            Log("  RedirectCall: could not place a branch island for %p", reinterpret_cast<void*>(a_callSite));
            return false;
        }
        if (a_previous)
        {
            *a_previous = previous;
        }
        return true;
    }

    bool InstallDetour(std::uintptr_t a_target, void* a_detour, void** a_original) noexcept
    {
        AcquireSRWLockExclusive(&g_patchLock);
        if (!g_minHookReady)
        {
            const MH_STATUS status = MH_Initialize();
            g_minHookReady = status == MH_OK || status == MH_ERROR_ALREADY_INITIALIZED;
        }
        MH_STATUS status = g_minHookReady ? MH_OK : MH_ERROR_NOT_INITIALIZED;
        if (status == MH_OK)
        {
            status = MH_CreateHook(reinterpret_cast<void*>(a_target), a_detour, a_original);
        }
        if (status == MH_OK)
        {
            status = MH_EnableHook(reinterpret_cast<void*>(a_target));
        }
        ReleaseSRWLockExclusive(&g_patchLock);
        if (status != MH_OK)
        {
            Log("  MinHook failed at %p: %s", reinterpret_cast<void*>(a_target), MH_StatusToString(status));
            return false;
        }
        return true;
    }
} // namespace f4fix
