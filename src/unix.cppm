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
 * wird nullptr zurückgegeben. Es werden bewusst keine potenziell werfenden Klassen
 * verwendet (keine fs::path-Operationen, keine std::string-Konvertierungen), sondern
 * nur nicht werfende C-String-Operationen und new(std::nothrow).
 */

module;

#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <memory>
#include <new>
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

    /**
     * @brief Konkateniert mehrere Zeichenketten in einen dynamisch alloziierten, nullterminierten Puffer.
     * @param parts Die zu konkatenierenden Zeichenketten.
     * @return std::unique_ptr<fs::path::value_type[]> Der alloziierte Puffer oder nullptr bei Speicherfehler.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> concat_c_strings(std::initializer_list<std::string_view> parts) noexcept
    {
        std::size_t total = 0;
        for (const auto part : parts)
            total += part.size();

        auto result = std::unique_ptr<fs::path::value_type[]>(new (std::nothrow) fs::path::value_type[total + 1]);

        if (!result)
            return nullptr;

        auto* out = result.get();
        for (const auto part : parts)
        {
            std::memcpy(out, part.data(), part.size());
            out += part.size();
        }
        *out = '\0';
        return result;
    }

    /**
     * @brief Hängt einen Unterpfad an einen Basis-Pfad an und fügt bei Bedarf ein '/' ein.
     * @param base Der Basis-Pfad.
     * @param leaf Der anzuhängende Pfadbestandteil.
     * @return std::unique_ptr<fs::path::value_type[]> Der zusammengesetzte Pfad oder nullptr bei Misserfolg.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> join_path_c_string(std::string_view base, std::string_view leaf) noexcept
    {
        if (base.empty() || base.back() == '/' || leaf.empty() || leaf.front() == '/')
            return concat_c_strings({ base, leaf });

        return concat_c_strings({ base, "/", leaf });
    }

    /**
     * @brief Ermittelt das Elternverzeichnis eines Pfades (alles vor dem letzten '/').
     * @param path Der Pfad.
     * @return std::string_view Das Elternverzeichnis.
     */
    [[nodiscard]] std::string_view parent_dir_of(std::string_view path) noexcept
    {
        const auto pos = path.find_last_of('/');

        if (pos == std::string_view::npos)
            return {};

        return path.substr(0, pos);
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
        if (!app_name)
            return nullptr;

        std::error_code ec;
        const auto temp = fs::temp_directory_path(ec);

        if (ec)
            return nullptr;

        return join_path_c_string(temp.native(), app_name);
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_data_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.local/share/", app_name });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_config_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.config/", app_name });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_cache_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.cache/", app_name });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_user_log_dir(const char* app_name) noexcept
    {
        if (!app_name)
            return nullptr;

        auto home = get_home_dir();
        if (!home)
            return nullptr;

        return concat_c_strings({ home.get(), "/.local/state/", app_name, "/log" });
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_unix_static_data_dir(const fs::path::value_type* exe_dir, const char* app_name) noexcept
    {
        if (!exe_dir || !app_name)
            return nullptr;

        return concat_c_strings({ parent_dir_of(exe_dir), "/share/", app_name });
    }
}
