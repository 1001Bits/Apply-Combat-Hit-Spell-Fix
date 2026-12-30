#include "f4fix/Ini.h"

#include <windows.h>

#include <cwchar>
#include <cwctype>
#include <iterator>

namespace f4fix
{
    namespace
    {
        void ThisModuleAnchor() noexcept {}

        bool ReadRaw(const wchar_t* a_path, const wchar_t* a_section, const wchar_t* a_key, wchar_t* a_out,
                     DWORD a_count) noexcept
        {
            constexpr wchar_t kMissing[] = L"\x01missing";
            const DWORD length = GetPrivateProfileStringW(a_section, a_key, kMissing, a_out, a_count, a_path);
            return length > 0 && wcscmp(a_out, kMissing) != 0;
        }
    } // namespace

    Settings::Settings() noexcept
    {
        HMODULE module = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCWSTR>(&ThisModuleAnchor), &module))
        {
            return;
        }
        const DWORD length = GetModuleFileNameW(module, m_path, static_cast<DWORD>(std::size(m_path)));
        if (length == 0 || length >= std::size(m_path))
        {
            m_path[0] = L'\0';
            return;
        }
        wchar_t* dot = wcsrchr(m_path, L'.');
        const wchar_t* slash = wcsrchr(m_path, L'\\');
        if (!dot || (slash && dot < slash) || wcscpy_s(dot, std::size(m_path) - static_cast<std::size_t>(dot - m_path), L".ini") != 0)
        {
            m_path[0] = L'\0';
            return;
        }
        m_exists = GetFileAttributesW(m_path) != INVALID_FILE_ATTRIBUTES;
    }

    bool Settings::GetBool(const wchar_t* a_section, const wchar_t* a_key, bool a_default) const noexcept
    {
        wchar_t value[64]{};
        if (!m_exists || !ReadRaw(m_path, a_section, a_key, value, static_cast<DWORD>(std::size(value))))
        {
            return a_default;
        }
        if (_wcsicmp(value, L"1") == 0 || _wcsicmp(value, L"true") == 0 || _wcsicmp(value, L"yes") == 0 ||
            _wcsicmp(value, L"on") == 0)
        {
            return true;
        }
        if (_wcsicmp(value, L"0") == 0 || _wcsicmp(value, L"false") == 0 || _wcsicmp(value, L"no") == 0 ||
            _wcsicmp(value, L"off") == 0)
        {
            return false;
        }
        return a_default;
    }

    std::int32_t Settings::GetInt(const wchar_t* a_section, const wchar_t* a_key, std::int32_t a_default) const noexcept
    {
        wchar_t value[64]{};
        if (!m_exists || !ReadRaw(m_path, a_section, a_key, value, static_cast<DWORD>(std::size(value))))
        {
            return a_default;
        }
        wchar_t* end = nullptr;
        const long parsed = wcstol(value, &end, 0);
        return end != value ? static_cast<std::int32_t>(parsed) : a_default;
    }

    float Settings::GetFloat(const wchar_t* a_section, const wchar_t* a_key, float a_default) const noexcept
    {
        wchar_t value[64]{};
        if (!m_exists || !ReadRaw(m_path, a_section, a_key, value, static_cast<DWORD>(std::size(value))))
        {
            return a_default;
        }
        wchar_t* end = nullptr;
        const float parsed = wcstof(value, &end);
        return end != value ? parsed : a_default;
    }
} // namespace f4fix
