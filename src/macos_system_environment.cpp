/**
 * @file
 * @brief Plattformspezifische Implementierung für macOS (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <sys/syslimits.h>
#include <mach-o/dyld.h>

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <new>
#include <string_view>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    [[nodiscard]] bool is_macos_bundle(const fs::path::value_type* exe_dir) noexcept
    {
        if (!exe_dir)
            return false;

        return std::string_view{ exe_dir }.find("Contents/MacOS") != std::string_view::npos;
    }

    /**
     * @brief Wendet realpath an und kopiert das Ergebnis in einen alloziierten Puffer.
     *
     * realpath mit nullptr alloziert dynamisch — Pfade beliebiger Länge.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> realpath_c_string(const char* path) noexcept
    {
        char* resolved = realpath(path, nullptr);

        if (!resolved)
            return nullptr;

        auto result = make_c_string(resolved);
        std::free(resolved);
        return result;
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_data_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Application Support/", app_name });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_config_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Preferences/", app_name });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_cache_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Caches/", app_name });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_log_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Logs/", app_name });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_bundle_static_data_dir(const fs::path::value_type* exe_dir, const char* app_name) noexcept
    {
        if (!exe_dir || !app_name)
            return nullptr;

        return concat_c_strings({ parent_dir_of(exe_dir), "/Resources/", app_name });
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::executable_path() const noexcept
    {
        char path[PATH_MAX]{};
        uint32_t size = sizeof(path);

        if (_NSGetExecutablePath(path, &size) != 0)
        {
            // Puffer zu klein: size enthält die nötige Größe — erneut versuchen
            auto buffer = std::unique_ptr<char[]>(new (std::nothrow) char[size]);
            if (!buffer)
                return nullptr;

            if (_NSGetExecutablePath(buffer.get(), &size) != 0)
                return nullptr;

            return realpath_c_string(buffer.get());
        }

        return realpath_c_string(path);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::static_data_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_bundle_static_data_dir(exe_dir, app_name)
            : get_unix_static_data_dir(exe_dir, app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::data_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_data_dir(app_name)
            : get_unix_user_data_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::user_config_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_config_dir(app_name)
            : get_unix_user_config_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::cache_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_cache_dir(app_name)
            : get_unix_user_cache_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::log_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_log_dir(app_name)
            : get_unix_user_log_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::temp_dir(const char* app_name) const noexcept
    {
        return get_temp_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::home_dir() const noexcept
    {
        return get_home_dir();
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::shared_config_dir(const char* app_name) const noexcept
    {
        if (!app_name)
            return nullptr;

        return concat_c_strings({ "/Library/Preferences/", app_name });
    }
}
