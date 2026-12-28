/**
 * @file
 * @brief Gemeinsame UNIX-Implementierungen für pfadfinder (linux und macOS)
 * @author Martin Fehrs
 *
 * Dieses Modul enthält plattformübergreifende UNIX-spezifische Implementierungen,
 * die sowohl von Linux als auch von macOS verwendet werden.
 *
 * Die Funktionen liefern Pfade als dynamisch alloziierte, nullterminierte C-Zeichenkette
 * (default_system_environment::char_type, unter Unix char) zurück; bei Misserfolg nullptr.
 */

module;

#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <span>
#include <string_view>

#include <gsl/util>
#include <sys/stat.h>

module pfadfinder:unix;

import :errors;
import :system_environment;

namespace pfadfinder
{
    constexpr std::size_t max_path_length = static_cast<std::size_t>((std::numeric_limits<gsl::index>::max)() - 1);

    [[nodiscard]] default_system_environment::string_pointer concat_c_strings(std::initializer_list<std::string_view> parts) noexcept
    {
        std::size_t total = 0;
        for (const auto part : parts)
        {
            if (part.size() > max_path_length - total)
                return nullptr;
            total += part.size();
        }

        auto result = default_system_environment::allocate_path(total + 1);

        if (!result)
            return nullptr;

        std::span<default_system_environment::char_type> view{ result.get(), total + 1 };
        gsl::index offset = 0;
        for (const auto part : parts)
        {
            const auto part_size = gsl::narrow_cast<gsl::index>(part.size());
            if (part_size > 0)
                std::memcpy(&gsl::at(view, offset), part.data(), part.size());
            offset += part_size;
        }
        gsl::at(view, offset) = '\0';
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
            return {};

        return path.substr(0, pos);
    }

    [[nodiscard]] default_system_environment::string_pointer get_home_dir() noexcept
    {
        const char* home = std::getenv("HOME");

        if (!home)
            return nullptr;

        return concat_c_strings({ home });
    }

    [[nodiscard]] bool is_existing_directory(const char* path) noexcept
    {
        struct stat status {};

        return ::stat(path, &status) == 0 && S_ISDIR(status.st_mode);
    }

    [[nodiscard]] const char* find_temp_directory() noexcept
    {
        for (const char* name : { "TMPDIR", "TMP", "TEMP", "TEMPDIR" })
        {
            const char* path = std::getenv(name);
            if (path)
                return is_existing_directory(path) ? path : nullptr;
        }

        return is_existing_directory("/tmp") ? "/tmp" : nullptr;
    }

    [[nodiscard]] default_system_environment::string_pointer get_temp_dir(std::string_view app_name) noexcept
    {
        const char* temp = find_temp_directory();

        if (!temp)
            return nullptr;

        return join_path_c_string(temp, app_name);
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
