/**
 * @file
 * @brief Plattformspezifische Implementierung für Linux (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <unistd.h>
#include <linux/limits.h>

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    std::optional<fs::path> default_system_environment::executable_path() const
    {
        // Wachstums-Schleife: readlink trunkiert bei zu kleinem Puffer und liefert dann
        // die volle Puffergroesse zurueck — das signalisiert die Trunkierung
        std::size_t buffer_size = PATH_MAX;

        for (;;)
        {
            std::vector<char> buffer(buffer_size);
            const ssize_t len = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);

            if (len == -1)
                return std::nullopt;

            // readlink liefert keinen NUL-Terminator
            if (static_cast<std::size_t>(len) < buffer.size() - 1)
                return fs::path{ std::string_view{ buffer.data(), static_cast<std::size_t>(len) } };

            if (buffer_size >= (1U << 20))
                return std::nullopt;

            buffer_size *= 2;
        }
    }

    fs::path default_system_environment::static_data_dir(const fs::path& exe_dir, const std::string& app_name) const
    {
        return get_unix_static_data_dir(exe_dir, app_name);
    }

    std::optional<fs::path> default_system_environment::data_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        return get_unix_user_data_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::user_config_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        return get_unix_user_config_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::cache_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        return get_unix_user_cache_dir(app_name);
    }

    std::optional<fs::path> default_system_environment::log_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const
    {
        return get_unix_user_log_dir(app_name);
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
        return fs::path{ "/etc" } / app_name;
    }
}
