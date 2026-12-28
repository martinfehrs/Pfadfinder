/**
 * @file
 * @brief Plattformspezifische Implementierung für macOS (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <mach-o/dyld.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

#include <gsl/pointers>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace
{
    void free_path(gsl::owner<char*> p) noexcept
    {
        std::free(p); // NOLINT(cppcoreguidelines-no-malloc)
    }
}

namespace pfadfinder
{
    [[nodiscard]] bool is_macos_bundle(std::basic_string_view<default_system_environment::char_type> exe_dir) noexcept
    {
        return exe_dir.find("Contents/MacOS") != std::basic_string_view<default_system_environment::char_type>::npos;
    }

    [[nodiscard]] default_system_environment::string_pointer get_macos_user_data_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Application Support/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer get_macos_user_config_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Preferences/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer get_macos_user_cache_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Caches/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer get_macos_user_log_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Logs/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer get_macos_bundle_static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) noexcept
    {
        return concat_c_strings({ parent_dir_of(exe_dir), "/Resources/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer realpath_dynamic(const char* path) noexcept
    {
        char* resolved = realpath(path, nullptr);

        if (!resolved)
            return nullptr;

        return { resolved, &free_path };
    }

    default_system_environment::string_pointer default_system_environment::executable_path() const noexcept
    {
        constexpr std::uint32_t initial_buffer_size = 256; // Startgröße; meist gelingt der erste Versuch

        std::uint32_t size = initial_buffer_size;

        for (;;)
        {
            auto buffer = default_system_environment::allocate_path(size);

            if (!buffer)
                return nullptr;

            std::uint32_t needed = size;

            if (_NSGetExecutablePath(buffer.get(), &needed) == 0)
                return realpath_dynamic(buffer.get());

            if (needed <= size)
                return nullptr;

            size = needed;
        }
    }

    default_system_environment::string_pointer default_system_environment::static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_bundle_static_data_dir(exe_dir, app_name)
            : get_unix_static_data_dir(exe_dir, app_name);
    }

    default_system_environment::string_pointer default_system_environment::data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_data_dir(app_name)
            : get_unix_user_data_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::user_config_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_config_dir(app_name)
            : get_unix_user_config_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::cache_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_cache_dir(app_name)
            : get_unix_user_cache_dir(app_name);
    }

    default_system_environment::string_pointer default_system_environment::log_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_log_dir(app_name)
            : get_unix_user_log_dir(app_name);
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
        return concat_c_strings({ "/Library/Preferences/", app_name });
    }
}
