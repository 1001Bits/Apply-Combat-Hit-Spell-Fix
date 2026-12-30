#pragma once

#include <cstdint>

namespace f4fix
{
    // Reads <plugin dll path with .ini extension>, i.e. Data\F4SE\Plugins\<Name>.ini.
    // Missing files or keys return the supplied defaults.
    class Settings
    {
    public:
        Settings() noexcept;

        [[nodiscard]] bool Exists() const noexcept { return m_exists; }
        [[nodiscard]] const wchar_t* Path() const noexcept { return m_path; }

        [[nodiscard]] bool GetBool(const wchar_t* a_section, const wchar_t* a_key, bool a_default) const noexcept;
        [[nodiscard]] std::int32_t GetInt(const wchar_t* a_section, const wchar_t* a_key,
                                          std::int32_t a_default) const noexcept;
        [[nodiscard]] float GetFloat(const wchar_t* a_section, const wchar_t* a_key, float a_default) const noexcept;

    private:
        wchar_t m_path[520]{};
        bool m_exists = false;
    };
} // namespace f4fix
