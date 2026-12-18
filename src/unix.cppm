/**
 * @file
 * @brief Gemeinsame UNIX-Implementierungen für pfadfinder (linux und macOS)
 * @author Martin Fehrs
 *
 * Dieses Modul enthält plattformübergreifende UNIX-spezifische Implementierungen,
 * die sowohl von Linux als auch von macOS verwendet werden.
 *
 * Alle Funktionen sind ausnahmefrei (noexcept) und liefern Pfade als dynamisch
 * alloziierte, nullterminierte C-Zeichenkette beliebiger Länge zurück. Bei Misserfolg
 * wird nullptr zurückgegeben.
 */

module;

#include <cstring>
#include <filesystem>
#include <memory>
#include <new>
#include <string>
#include <string_view>
#include <system_error>

#include <unistd.h>

module pfadfinder:unix;

import :errors;

namespace fs = std::filesystem;

namespace pfadfinder
{
    /**
     * @brief Kopiert eine Zeichenkette in einen dynamisch alloziierten, nullterminierten Puffer.
     * @param str Die zu kopierende Zeichenkette.
     * @return std::unique_ptr<fs::path::value_type[]> Der alloziierte Puffer oder nullptr bei Speicherfehler.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> make_c_string(std::string_view str) noexcept
    {
        auto result = std::unique_ptr<fs::path::value_type[]>(new (std::nothrow) fs::path::value_type[str.size() + 1]);

        if (!result)
            return nullptr;

        std::memcpy(result.get(), str.data(), str.size());
        result[str.size()] = '\0';
        return result;
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_home_dir() noexcept
    {
        const char* home = std::getenv("HOME");

        if (!home)
            return nullptr;

        return make_c_string(home);
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_temp_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            std::error_code ec;
            const auto temp = fs::temp_directory_path(ec);

            if (ec)
                return nullptr;

            return make_c_string((temp / app_name).string());
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_data_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/.local/share/" + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_config_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/.config/" + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_cache_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/.cache/" + app_name);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_log_dir(const char* app_name) noexcept
    {
        try
        {
            if (!app_name)
                return nullptr;

            auto home = get_home_dir();
            if (!home)
                return nullptr;

            return make_c_string(std::string{ home.get() } + "/.local/state/" + app_name + "/log");
        }
        catch (...)
        {
            return nullptr;
        }
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_static_data_dir(const fs::path::value_type* exe_dir, const char* app_name) noexcept
    {
        try
        {
            if (!exe_dir || !app_name)
                return nullptr;

            return make_c_string((fs::path{ exe_dir }.parent_path() / "share" / app_name).string());
        }
        catch (...)
        {
            return nullptr;
        }
    }
}
