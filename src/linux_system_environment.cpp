/**
 * @file
 * @brief Plattformspezifische Implementierung für Linux (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <unistd.h>
#include <linux/limits.h>

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    std::unique_ptr<fs::path::value_type[]> default_system_environment::executable_path() const noexcept
    {
        try
        {
            std::array<char, PATH_MAX> path{};
            const ssize_t len = readlink("/proc/self/exe", path.data(), std::size(path) - 1);

            if (len == -1)
                return nullptr;

            // readlink liefern kein NUL-Terminator; len == Puffergröße bedeutet mögliche Trunkierung
            if (static_cast<std::size_t>(len) == std::size(path) - 1)
                return nullptr;

            return make_c_string(std::string_view{ path.data(), static_cast<std::size_t>(len) });
        }
        catch (...)
        {
            return nullptr;
        }
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::static_data_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return get_unix_static_data_dir(exe_dir, app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::data_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return get_unix_user_data_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::user_config_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return get_unix_user_config_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::cache_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return get_unix_user_cache_dir(app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::log_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return get_unix_user_log_dir(app_name);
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

            return make_c_string(std::string{ "/etc/" } + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }
}
