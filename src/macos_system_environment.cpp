/**
 * @file
 * @brief Plattformspezifische Implementierung für macOS (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <sys/syslimits.h>
#include <mach-o/dyld.h>

#include <filesystem>
#include <optional>
#include <string>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    [[nodiscard]] bool is_macos_bundle(const fs::path& exe_dir)
    {
        const auto exe_dir_str = exe_dir.string();
        return exe_dir_str.find("Contents/MacOS") != std::string::npos;
    }

    [[nodiscard]] std::optional<fs::path> get_macos_user_data_dir(const std::string& app_name)
    {
        auto home = get_home_dir();
        if (!home.has_value())
            return std::nullopt;

        return *home / "Library" / "Application Support" / app_name;
    }

    [[nodiscard]] std::optional<fs::path> get_macos_user_config_dir(const std::string& app_name)
    {
        auto home = get_home_dir();
        if (!home.has_value())
            return std::nullopt;

        return *home / "Library" / "Preferences" / app_name;
    }

    [[nodiscard]] std::optional<fs::path> get_macos_user_cache_dir(const std::string& app_name)
    {
        auto home = get_home_dir();
        if (!home.has_value())
            return std::nullopt;

        return *home / "Library" / "Caches" / app_name;
    }

    [[nodiscard]] std::optional<fs::path> get_macos_user_log_dir(const std::string& app_name)
    {
        auto home = get_home_dir();
        if (!home.has_value())
            return std::nullopt;

        return *home / "Library" / "Logs" / app_name;
    }

    [[nodiscard]] fs::path get_macos_bundle_static_data_dir(const fs::path& exe_dir, const std::string& app_name)
    {
        return exe_dir.parent_path() / "Resources" / app_name;
    }

    std::optional<fs::path> default_system_environment::executable_path() const
    {
        char path[PATH_MAX]{};
        uint32_t size = sizeof(path);

        // C-API erwartet Zeiger: expliziter Cast statt implizitem Array-Zerfall
        if (_NSGetExecutablePath(static_cast<char*>(path), &size) != 0)
            return std::nullopt;

        char real_path[PATH_MAX]{};

        if (realpath(static_cast<char*>(path), static_cast<char*>(real_path)) == nullptr)
            return std::nullopt;

        return fs::path{ real_path };
    }

    fs::path default_system_environment::static_data_dir(const fs::path& exe_dir, const std::string& app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_bundle_static_data_dir(exe_dir, app_name)
            : get_unix_static_data_dir(exe_dir, app_name);
    }

    std::optional<fs::path> default_system_environment::data_dir(const fs::path& exe_dir, const std::string& app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_data_dir(app_name)
            : get_unix_user_data_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::user_config_dir(const fs::path& exe_dir, const std::string& app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_config_dir(app_name)
            : get_unix_user_config_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::cache_dir(const fs::path& exe_dir, const std::string& app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_cache_dir(app_name)
            : get_unix_user_cache_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::log_dir(const fs::path& exe_dir, const std::string& app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_log_dir(app_name)
            : get_unix_user_log_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::temp_dir(const std::string& app_name) const
    {
        return get_temp_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::home_dir() const
    {
        return get_home_dir();
    }

    std::optional<fs::path> default_system_environment::shared_config_dir(const std::string& app_name) const
    {
        return fs::path{ "/Library/Preferences" } / app_name;
    }
}
