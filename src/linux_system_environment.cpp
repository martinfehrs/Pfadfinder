/**
 * @file
 * @brief Plattformspezifische Implementierung für Linux (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <unistd.h>
#include <linux/limits.h>

#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::executable_path() const
    {
        std::size_t buffer_size = PATH_MAX;

        for (;;)
        {
            std::vector<char> buffer(buffer_size);
            const ssize_t len = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);

            if (len == -1)
                return nullptr;

            if (static_cast<std::size_t>(len) < buffer.size() - 1)
                return concat_c_strings({ std::string_view{ buffer.data(), static_cast<std::size_t>(len) } });

            if (buffer_size >= (1U << 20))
                return nullptr;

            buffer_size *= 2;
        }
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return get_unix_static_data_dir(exe_dir, app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::data_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return get_unix_user_data_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::user_config_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return get_unix_user_config_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::cache_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return get_unix_user_cache_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::log_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return get_unix_user_log_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::temp_dir(std::string_view app_name) const
    {
        return get_temp_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::home_dir() const
    {
        return get_home_dir();
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::shared_config_dir(std::string_view app_name) const
    {
        return concat_c_strings({ "/etc/", app_name });
    }
}
