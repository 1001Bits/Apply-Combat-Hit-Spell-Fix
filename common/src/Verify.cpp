#include "f4fix/Verify.h"

#include "f4fix/Log.h"

#include <windows.h>

#include <cstdio>

namespace f4fix
{
    namespace
    {
        int HexValue(char a_char) noexcept
        {
            if (a_char >= '0' && a_char <= '9')
            {
                return a_char - '0';
            }
            if (a_char >= 'A' && a_char <= 'F')
            {
                return a_char - 'A' + 10;
            }
            if (a_char >= 'a' && a_char <= 'f')
            {
                return a_char - 'a' + 10;
            }
            return -1;
        }

        bool IsReadable(const void* a_address, std::size_t a_size) noexcept
        {
            auto cursor = reinterpret_cast<std::uintptr_t>(a_address);
            const std::uintptr_t end = cursor + a_size;
            while (cursor < end)
            {
                MEMORY_BASIC_INFORMATION info{};
                if (VirtualQuery(reinterpret_cast<const void*>(cursor), &info, sizeof(info)) != sizeof(info) ||
                    info.State != MEM_COMMIT || (info.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0)
                {
                    return false;
                }
                cursor = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
            }
            return true;
        }

        void LogBytes(const char* a_label, const std::uint8_t* a_bytes, std::size_t a_count) noexcept
        {
            char line[3 * 24 + 1]{};
            std::size_t used = 0;
            for (std::size_t i = 0; i < a_count && i < 24; ++i)
            {
                used += static_cast<std::size_t>(std::snprintf(line + used, sizeof(line) - used, "%02X ", a_bytes[i]));
            }
            Log("      %s %s", a_label, line);
        }
    } // namespace

    bool VerifyChecks(const ByteCheck* a_checks, std::size_t a_count) noexcept
    {
        return ImageBase() != 0 && VerifyChecksAt(ImageBase(), ImageSize(), a_checks, a_count);
    }

    bool VerifyChecksAt(std::uintptr_t a_base, std::size_t a_size, const ByteCheck* a_checks,
                        std::size_t a_count) noexcept
    {
        bool allMatch = true;
        for (std::size_t index = 0; index < a_count; ++index)
        {
            const ByteCheck& check = a_checks[index];
            if (static_cast<std::size_t>(check.rva) > a_size || check.size > a_size - check.rva)
            {
                Log("  check %zu at +0x%07X: outside the executable image", index, check.rva);
                allMatch = false;
                continue;
            }
            const auto* actual = reinterpret_cast<const std::uint8_t*>(a_base + check.rva);
            if (!IsReadable(actual, check.size))
            {
                Log("  check %zu at +0x%07X: memory not readable", index, check.rva);
                allMatch = false;
                continue;
            }

            const char* cursor = check.hex;
            std::size_t offset = 0;
            std::size_t mismatchAt = static_cast<std::size_t>(-1);
            std::uint8_t expected[24]{};
            bool wellFormed = true;
            while (*cursor && offset < check.size)
            {
                while (*cursor == ' ')
                {
                    ++cursor;
                }
                if (!cursor[0] || !cursor[1])
                {
                    wellFormed = false;
                    break;
                }
                if (cursor[0] == '?' && cursor[1] == '?')
                {
                    if (mismatchAt != static_cast<std::size_t>(-1) && offset - mismatchAt < 24)
                    {
                        expected[offset - mismatchAt] = actual[offset];
                    }
                }
                else
                {
                    const int high = HexValue(cursor[0]);
                    const int low = HexValue(cursor[1]);
                    if (high < 0 || low < 0)
                    {
                        wellFormed = false;
                        break;
                    }
                    const auto value = static_cast<std::uint8_t>((high << 4) | low);
                    if (mismatchAt == static_cast<std::size_t>(-1) && actual[offset] != value)
                    {
                        mismatchAt = offset;
                    }
                    if (mismatchAt != static_cast<std::size_t>(-1) && offset - mismatchAt < 24)
                    {
                        expected[offset - mismatchAt] = value;
                    }
                }
                cursor += 2;
                ++offset;
            }

            if (!wellFormed || offset != check.size)
            {
                Log("  check %zu at +0x%07X: malformed table entry", index, check.rva);
                allMatch = false;
            }
            else if (mismatchAt != static_cast<std::size_t>(-1))
            {
                Log("  check %zu at +0x%07X: bytes differ at +0x%zX", index, check.rva, mismatchAt);
                const std::size_t shown = (check.size - mismatchAt) < 24 ? (check.size - mismatchAt) : 24;
                LogBytes("expected", expected, shown);
                LogBytes("found   ", actual + mismatchAt, shown);
                allMatch = false;
            }
        }
        return allMatch;
    }
} // namespace f4fix
