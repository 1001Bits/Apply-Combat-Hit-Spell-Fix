#pragma once

#include <cstddef>
#include <cstdint>

namespace f4fix
{
    // Writes bytes into protected code and flushes the instruction cache.
    [[nodiscard]] bool WriteCode(std::uintptr_t a_address, const void* a_bytes, std::size_t a_size) noexcept;

    // Overwrites the first 14 bytes at a_address with `jmp qword ptr [rip+0]; dq a_target`.
    // Used to replace a whole game function whose body was verified beforehand.
    [[nodiscard]] bool WriteAbsoluteJump(std::uintptr_t a_address, const void* a_target) noexcept;

    // Makes the 5-byte `call rel32` at a_callSite call a_target through a branch island placed
    // within +-2 GB of the executable. a_previous receives the call's original target.
    [[nodiscard]] bool RedirectCall(std::uintptr_t a_callSite, const void* a_target, std::uintptr_t* a_previous) noexcept;

    // MinHook detour: a_original receives the trampoline that runs the original function.
    [[nodiscard]] bool InstallDetour(std::uintptr_t a_target, void* a_detour, void** a_original) noexcept;
} // namespace f4fix
