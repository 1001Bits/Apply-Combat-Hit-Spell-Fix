#include "f4fix/Log.h"

#include "f4fix/Runtime.h"

#include <windows.h>
#include <shlobj.h>

#include <cstdarg>
#include <cstdio>
#include <cwchar>
#include <fcntl.h>
#include <io.h>
#include <iterator>
#include <share.h>
#include <sys/stat.h>

namespace f4fix
{
    namespace
    {
        FILE* g_log = nullptr;
        SRWLOCK g_lock = SRWLOCK_INIT;

        void OpenShared(const wchar_t* a_path) noexcept
        {
            int descriptor = -1;
            if (_wsopen_s(&descriptor, a_path, _O_WRONLY | _O_CREAT | _O_TRUNC | _O_TEXT, _SH_DENYWR,
                          _S_IREAD | _S_IWRITE) != 0 ||
                descriptor < 0)
            {
                return;
            }
            g_log = _fdopen(descriptor, "w");
            if (!g_log)
            {
                _close(descriptor);
            }
        }
    } // namespace

    void OpenLog(const wchar_t* a_name) noexcept
    {
        if (g_log || !a_name)
        {
            return;
        }

        wchar_t path[MAX_PATH * 2]{};
        PWSTR documents = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &documents)))
        {
            const wchar_t* game = IsVRExecutable() ? L"Fallout4VR" : L"Fallout4";
            if (swprintf_s(path, L"%s\\My Games\\%s\\F4SE", documents, game) >= 0)
            {
                SHCreateDirectoryExW(nullptr, path, nullptr);
                if (wcscat_s(path, L"\\") == 0 && wcscat_s(path, a_name) == 0 && wcscat_s(path, L".log") == 0)
                {
                    OpenShared(path);
                }
            }
            CoTaskMemFree(documents);
        }

        if (!g_log)
        {
            const DWORD length = GetTempPathW(static_cast<DWORD>(std::size(path)), path);
            if (length != 0 && length < std::size(path) && wcscat_s(path, a_name) == 0 &&
                wcscat_s(path, L".log") == 0)
            {
                OpenShared(path);
            }
        }
    }

    void Log(const char* a_format, ...) noexcept
    {
        if (!g_log || !a_format)
        {
            return;
        }
        SYSTEMTIME now{};
        GetLocalTime(&now);
        AcquireSRWLockExclusive(&g_lock);
        std::fprintf(g_log, "[%02u:%02u:%02u.%03u] ", now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
        va_list arguments;
        va_start(arguments, a_format);
        std::vfprintf(g_log, a_format, arguments);
        va_end(arguments);
        std::fputc('\n', g_log);
        std::fflush(g_log);
        ReleaseSRWLockExclusive(&g_lock);
    }
} // namespace f4fix
