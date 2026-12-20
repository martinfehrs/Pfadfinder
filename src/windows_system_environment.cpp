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
#include <string_view>

module pfadfinder;

namespace fs = std::filesystem;

namespace
{
    [[nodiscard]] std::optional<std::wstring> acp_to_wide(std::string_view str)
    {
        if (str.empty())
            return std::wstring{};

        const int wide_len = MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);

        if (wide_len <= 0)
            return std::nullopt;

        std::wstring buffer(static_cast<std::size_t>(wide_len), L'\0');
        if (MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), buffer.data(), wide_len) != wide_len)
            return std::nullopt;

        return buffer;
    }
}

namespace pfadfinder
{
    std::optional<fs::path> default_system_environment::executable_path() const
    {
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

    fs::path default_system_environment::static_data_dir(const fs::path& exe_dir, [[maybe_unused]] std::string_view app_name) const
    {
        return exe_dir;
    }

    std::optional<fs::path> default_system_environment::data_dir([[maybe_unused]] const fs::path& exe_dir, std::string_view app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"APPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"APPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        const auto wide_app = acp_to_wide(app_name);

        if (!wide_app.has_value())
            return std::nullopt;

        return fs::path{ buffer } / *wide_app;
    }

    std::optional<fs::path> default_system_environment::user_config_dir([[maybe_unused]] const fs::path& exe_dir, std::string_view app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"APPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"APPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        const auto wide_app = acp_to_wide(app_name);

        if (!wide_app.has_value())
            return std::nullopt;

        return fs::path{ buffer } / *wide_app;
    }

    std::optional<fs::path> default_system_environment::cache_dir([[maybe_unused]] const fs::path& exe_dir, std::string_view app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        const auto wide_app = acp_to_wide(app_name);

        if (!wide_app.has_value())
            return std::nullopt;

        return fs::path{ buffer } / *wide_app / "Cache";
    }

    std::optional<fs::path> default_system_environment::log_dir([[maybe_unused]] const fs::path& exe_dir, std::string_view app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        const auto wide_app = acp_to_wide(app_name);

        if (!wide_app.has_value())
            return std::nullopt;

        return fs::path{ buffer } / *wide_app / "Logs";
    }

    std::optional<fs::path> default_system_environment::temp_dir(std::string_view app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"TEMP", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"TEMP", buffer.data(), size) == 0)
            return std::nullopt;

        const auto wide_app = acp_to_wide(app_name);

        if (!wide_app.has_value())
            return std::nullopt;

        return fs::path{ buffer } / *wide_app;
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

    std::optional<fs::path> default_system_environment::shared_config_dir(std::string_view app_name) const
    {
        DWORD size = GetEnvironmentVariableW(L"ALLUSERSAPPDATA", nullptr, 0);

        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        if (GetEnvironmentVariableW(L"ALLUSERSAPPDATA", buffer.data(), size) == 0)
            return std::nullopt;

        const auto wide_app = acp_to_wide(app_name);

        if (!wide_app.has_value())
            return std::nullopt;

        return fs::path{ buffer } / *wide_app;
    }
}
