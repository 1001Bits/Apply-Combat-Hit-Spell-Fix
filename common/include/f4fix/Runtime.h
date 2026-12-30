#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace f4fix
{
    enum class Runtime : std::uint8_t
    {
        kUnknown,
        kOG_1_10_163,
        kNG_1_10_984,
        kAE_1_11_191,
        kAE_1_11_221,
        kAE_1_11_240,
        kVR_1_2_72,
    };

    // Set of runtimes a plugin accepts, one bit per Runtime value.
    using RuntimeMask = std::uint32_t;

    [[nodiscard]] constexpr RuntimeMask RuntimeBit(Runtime a_runtime) noexcept
    {
        return RuntimeMask{1} << static_cast<std::uint32_t>(a_runtime);
    }

    inline constexpr RuntimeMask kAllRuntimes =
        RuntimeBit(Runtime::kOG_1_10_163) | RuntimeBit(Runtime::kNG_1_10_984) | RuntimeBit(Runtime::kAE_1_11_191) |
        RuntimeBit(Runtime::kAE_1_11_221) | RuntimeBit(Runtime::kAE_1_11_240) | RuntimeBit(Runtime::kVR_1_2_72);
    inline constexpr RuntimeMask kVROnly = RuntimeBit(Runtime::kVR_1_2_72);

    [[nodiscard]] constexpr bool Accepts(RuntimeMask a_mask, Runtime a_runtime) noexcept
    {
        return a_runtime != Runtime::kUnknown && (a_mask & RuntimeBit(a_runtime)) != 0;
    }

    [[nodiscard]] bool IsVRExecutable() noexcept;

    // Maps the value F4SE reports (plus the executable name, for VR) to a supported runtime.
    [[nodiscard]] Runtime IdentifyRuntime(std::uint32_t a_reportedVersion) noexcept;

    [[nodiscard]] const char* RuntimeName(Runtime a_runtime) noexcept;

    // Reads the main executable's PE headers. Must succeed before any address is used.
    [[nodiscard]] bool InitImage() noexcept;

    [[nodiscard]] std::uintptr_t ImageBase() noexcept;
    [[nodiscard]] std::size_t ImageSize() noexcept;

    // True when [rva, rva + size) lies inside the loaded image.
    [[nodiscard]] bool IsImageRange(std::uint32_t a_rva, std::size_t a_size) noexcept;

    template <class T = std::uintptr_t>
    [[nodiscard]] T FromRva(std::uint32_t a_rva) noexcept
    {
        const std::uintptr_t address = ImageBase() + a_rva;
        if constexpr (std::is_integral_v<T>)
        {
            return static_cast<T>(address);
        }
        else
        {
            return reinterpret_cast<T>(address);
        }
    }
} // namespace f4fix
