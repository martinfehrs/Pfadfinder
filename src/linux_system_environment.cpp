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

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    default_system_environment::string_pointer default_system_environment::executable_path() const noexcept
    {
        constexpr std::size_t max_buffer_size = 1U << 20;
        std::size_t buffer_size = PATH_MAX;

        for (;;)
        {
            auto buffer = default_system_environment::allocate_path(buffer_size);

            if (!buffer)
                return nullptr;

            const ssize_t len = readlink("/proc/self/exe", buffer.get(), buffer_size - 1);

            if (len == -1)
                return nullptr;

            if (static_cast<std::size_t>(len) < buffer_size - 1)
                return concat_c_strings({ std::string_view{ buffer.get(), static_cast<std::size_t>(len) } });

            if (buffer_size >= max_buffer_size)
                return nullptr;

            buffer_size *= 2;
        }
    }

    default_system_environment::string_pointer default_system_environment::static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return get_unix_static_data_dir(exe_dir, app_name);
    }

    default_system_environment::string_pointer default_system_environment::data_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return get_unix_user_data_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::user_config_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return get_unix_user_config_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::cache_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return get_unix_user_cache_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::log_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return get_unix_user_log_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::temp_dir(std::string_view app_name) const noexcept
    {
        return get_temp_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::home_dir() const noexcept
    {
        return get_home_dir();
    }

    default_system_environment::string_pointer default_system_environment::shared_config_dir(std::string_view app_name) const noexcept
    {
        return concat_c_strings({ "/etc/", app_name });
    }
}
