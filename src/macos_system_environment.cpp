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
#include <string>
#include <vector>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    [[nodiscard]] bool is_macos_bundle(const fs::path::value_type* exe_dir) noexcept
    {
        try
        {
            if (!exe_dir)
                return false;

            return fs::path{ exe_dir }.string().find("Contents/MacOS") != std::string::npos;
        }
        catch (...)
        {
            return false;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_data_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/Library/Application Support/" + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_config_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/Library/Preferences/" + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_cache_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/Library/Caches/" + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_user_log_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/Library/Logs/" + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_macos_bundle_static_data_dir(const fs::path::value_type* exe_dir, const char* app_name) noexcept
    {
        try
        {
            if (!exe_dir || !app_name)
                return nullptr;

            return make_c_string((fs::path{ exe_dir }.parent_path() / "Resources" / app_name).string());
        }
        catch (...)
        {
            return nullptr;
        }
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::executable_path() const noexcept
    {
        try
        {
            char path[PATH_MAX]{};
            uint32_t size = sizeof(path);

            if (_NSGetExecutablePath(path, &size) != 0)
            {
                // Puffer zu klein: size enthält die nötige Größe — erneut versuchen
                std::vector<char> buffer(size);
                if (_NSGetExecutablePath(buffer.data(), &size) != 0)
                    return nullptr;

                char* resolved = realpath(buffer.data(), nullptr);
                if (!resolved)
                    return nullptr;

                auto result = make_c_string(resolved);
                std::free(resolved);
                return result;
            }

            // realpath mit nullptr alloziert dynamisch — Pfade beliebiger Länge
            char* resolved = realpath(path, nullptr);
            if (!resolved)
                return nullptr;

            auto result = make_c_string(resolved);
            std::free(resolved);
            return result;
        }
        catch (...)
        {
            return nullptr;
        }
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
        try
        {
            if (!app_name)
                return nullptr;

            return make_c_string(std::string{ "/Library/Preferences/" } + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }
}
