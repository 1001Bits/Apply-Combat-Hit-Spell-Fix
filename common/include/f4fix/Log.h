#pragma once

namespace f4fix
{
    // Opens Documents\My Games\Fallout4[VR]\F4SE\<a_name>.log (truncated on each launch).
    void OpenLog(const wchar_t* a_name) noexcept;

    // printf-style line; a newline is appended. Thread-safe.
    void Log(const char* a_format, ...) noexcept;
} // namespace f4fix
