/**
 * @file
 * @brief Plattformspezifische Implementierung für macOS (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <sys/syslimits.h>
#include <mach-o/dyld.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

module pfadfinder;

import :unix;

namespace fs = std::filesystem;

namespace pfadfinder
{
    [[nodiscard]] bool is_macos_bundle(std::basic_string_view<default_system_environment::char_type> exe_dir)
    {
        const std::string exe_dir_str{ exe_dir };
        return exe_dir_str.find("Contents/MacOS") != std::string::npos;
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> get_macos_user_data_dir(std::string_view app_name)
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Application Support/", app_name });
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> get_macos_user_config_dir(std::string_view app_name)
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Preferences/", app_name });
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> get_macos_user_cache_dir(std::string_view app_name)
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Caches/", app_name });
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> get_macos_user_log_dir(std::string_view app_name)
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/Library/Logs/", app_name });
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> get_macos_bundle_static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name)
    {
        return concat_c_strings({ parent_dir_of(exe_dir), "/Resources/", app_name });
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> realpath_dynamic(const char* path)
    {
        char* resolved = realpath(path, nullptr);

        if (!resolved)
            return nullptr;

        return { resolved, &default_system_environment::free_path };
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::executable_path() const
    {
        char path[PATH_MAX]{};
        uint32_t size = sizeof(path);

        if (_NSGetExecutablePath(static_cast<char*>(path), &size) != 0)
        {
            std::vector<char> buffer(size);

            if (_NSGetExecutablePath(buffer.data(), &size) != 0)
                return nullptr;

            return realpath_dynamic(buffer.data());
        }

        return realpath_dynamic(static_cast<const char*>(path));
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_bundle_static_data_dir(exe_dir, app_name)
            : get_unix_static_data_dir(exe_dir, app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_data_dir(app_name)
            : get_unix_user_data_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::user_config_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_config_dir(app_name)
            : get_unix_user_config_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::cache_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_cache_dir(app_name)
            : get_unix_user_cache_dir(app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::log_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return is_macos_bundle(exe_dir)
            ? get_macos_user_log_dir(app_name)
            : get_unix_user_log_dir(app_name);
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
        return concat_c_strings({ "/Library/Preferences/", app_name });
    }
}
