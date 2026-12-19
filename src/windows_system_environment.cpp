/**
 * @file
 * @brief Plattformspezifische Implementierung für Windows (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <filesystem>
#include <optional>
#include <string>

module pfadfinder;

namespace fs = std::filesystem;

namespace pfadfinder
{
    std::optional<fs::path> default_system_environment::executable_path() const
    {
        // Wachstums-Schleife: GetModuleFileNameW trunkiert bei zu kleinem Puffer,
        // ein Rueckgabewert == Puffergroesse signalisiert die Trunkierung
        std::size_t buffer_size = MAX_PATH;

        for (;;)
        {
            std::wstring buffer(buffer_size, L'\0');
            const DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer_size));

            if (len == 0)
                return std::nullopt;

            if (len < buffer_size)
            {
                buffer.resize(len);
                return fs::path{ buffer };
            }

            if (buffer_size >= 32768)
                return std::nullopt;

            buffer_size *= 2;
        }
    }

    fs::path default_system_environment::static_data_dir(const fs::path& exe_dir, [[maybe_unused]] const std::string& app_name) const
    {
        return exe_dir;
    }

    std::optional<fs::path> default_system_environment::data_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"APPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"APPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        return fs::path{ buffer } / app_name;
    }

    std::optional<fs::path> default_system_environment::user_config_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"APPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"APPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        return fs::path{ buffer } / app_name;
    }

    std::optional<fs::path> default_system_environment::cache_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        return fs::path{ buffer } / app_name / "Cache";
    }

    std::optional<fs::path> default_system_environment::log_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        return fs::path{ buffer } / app_name / "Logs";
    }

    std::optional<fs::path> default_system_environment::temp_dir(const std::string& app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"TEMP", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"TEMP", buffer.data(), size) == 0)
            return std::nullopt;

        return fs::path{ buffer } / app_name;
    }

    std::optional<fs::path> default_system_environment::home_dir() const
    {
        DWORD size = GetEnvironmentVariableW(L"USERPROFILE", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"USERPROFILE", buffer.data(), size) == 0)
            return std::nullopt;

        return fs::path{ buffer };
    }

    std::optional<fs::path> default_system_environment::shared_config_dir(const std::string& app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"ALLUSERSAPPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"ALLUSERSAPPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        return fs::path{ buffer } / app_name;
    }
}
