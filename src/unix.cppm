/**
 * @file
 * @brief Gemeinsame UNIX-Implementierungen für pfadfinder (linux und macOS)
 * @author Martin Fehrs
 *
 * Dieses Modul enthält plattformübergreifende UNIX-spezifische Implementierungen,
 * die sowohl von Linux als auch von macOS verwendet werden.
 *
 * Die Funktionen liefern Pfade als dynamisch alloziierte, nullterminierte C-Zeichenkette
 * (fs::path::value_type, unter Unix char) zurück; bei Misserfolg nullptr.
 */

module;

#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <memory>
#include <string_view>
#include <system_error>

#include <unistd.h>

module pfadfinder:unix;

import :errors;
import :system_environment;

namespace fs = std::filesystem;

namespace pfadfinder
{
    [[nodiscard]] default_system_environment::string_pointer concat_c_strings(std::initializer_list<std::string_view> parts) noexcept
    {
        std::size_t total = 0;
        for (const auto part : parts)
            total += part.size();

        auto result = default_system_environment::allocate_path(total + 1);

        if (!result)
            return nullptr;

        std::size_t offset = 0;
        for (const auto part : parts)
        {
            if (part.size() > 0)
                std::memcpy(&result[offset], part.data(), part.size());
            offset += part.size();
        }
        result[offset] = '\0';
        return result;
    }

    [[nodiscard]] default_system_environment::string_pointer join_path_c_string(std::string_view base, std::string_view leaf) noexcept
    {
        if (base.empty() || base.back() == '/' || leaf.empty() || leaf.front() == '/')
            return concat_c_strings({ base, leaf });

        return concat_c_strings({ base, "/", leaf });
    }

    [[nodiscard]] std::string_view parent_dir_of(std::string_view path) noexcept
    {
        const auto pos = path.find_last_of('/');

        if (pos == std::string_view::npos)
            return nullptr;

        return path.substr(0, pos);
    }

    [[nodiscard]] default_system_environment::string_pointer get_home_dir() noexcept
    {
        const char* home = std::getenv("HOME");

        if (!home)
            return nullptr;

        return concat_c_strings({ home });
    }

    [[nodiscard]] default_system_environment::string_pointer get_temp_dir(std::string_view app_name) noexcept
    {
        std::error_code ec;
        const auto temp = fs::temp_directory_path(ec);

        if (ec)
            return nullptr;

        return join_path_c_string(temp.native(), app_name);
    }

    [[nodiscard]] default_system_environment::string_pointer get_unix_user_data_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.local/share/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer get_unix_user_config_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.config/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer get_unix_user_cache_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.cache/", app_name });
    }

    [[nodiscard]] default_system_environment::string_pointer get_unix_user_log_dir(std::string_view app_name) noexcept
    {
        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.local/state/", app_name, "/log" });
    }

    [[nodiscard]] default_system_environment::string_pointer get_unix_static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) noexcept
    {
        return concat_c_strings({ parent_dir_of(exe_dir), "/share/", app_name });
    }
}
