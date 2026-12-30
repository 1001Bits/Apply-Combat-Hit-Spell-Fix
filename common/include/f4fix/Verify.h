#pragma once

#include "f4fix/Runtime.h"

#include <cstddef>
#include <cstdint>

namespace f4fix
{
    // One byte window of the executable that must match before a plugin patches anything.
    // `hex` is space-separated bytes; "??" marks a byte that may differ (relocated).
    struct ByteCheck
    {
        std::uint32_t rva;
        std::uint32_t size;
        const char* hex;
    };

    // Compares every window with the running executable and logs each mismatch.
    // Returns true only when all windows match.
    [[nodiscard]] bool VerifyChecks(const ByteCheck* a_checks, std::size_t a_count) noexcept;

    // Same comparison against an arbitrary RVA-addressed image (a_base + rva), e.g. a test copy.
    [[nodiscard]] bool VerifyChecksAt(std::uintptr_t a_base, std::size_t a_size, const ByteCheck* a_checks,
                                      std::size_t a_count) noexcept;

    // Finds the profile for a runtime in a generated profile table.
    template <class Profile, std::size_t N>
    [[nodiscard]] const Profile* FindProfile(const Profile (&a_profiles)[N], Runtime a_runtime) noexcept
    {
        for (const Profile& profile : a_profiles)
        {
            if (profile.runtime == a_runtime)
            {
                return &profile;
            }
        }
        return nullptr;
    }
} // namespace f4fix
