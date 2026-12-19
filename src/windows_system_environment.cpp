/**
 * @file
 * @brief Plattformspezifische Implementierung für Windows (pfadfinder:system_environment)
 * @author Martin Fehrs
 *
 * Alle Funktionen sind ausnahmefrei (noexcept) und verwenden bewusst keine potenziell
 * werfenden Klassen (keine std::wstring-Allokationen), sondern nur nicht werfende
 * C-String-Operationen, die wide API und new(std::nothrow).
 */

module;

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cwchar>
#include <filesystem>
#include <limits>
#include <memory>
#include <new>
#include <string_view>

module pfadfinder;

namespace fs = std::filesystem;

namespace
{
    /**
     * @brief Kopiert eine wide Zeichenkette in einen dynamisch alloziierten, nullterminierten Puffer.
     * @param str Die zu kopierende Zeichenkette.
     * @return std::unique_ptr<fs::path::value_type[]> Der alloziierte Puffer oder nullptr bei Speicherfehler.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> make_c_string(std::wstring_view str) noexcept
    {
        auto result = std::unique_ptr<fs::path::value_type[]>(new (std::nothrow) fs::path::value_type[str.size() + 1]);

        if (!result)
            return nullptr;

        if (str.size() > 0)
            std::wmemcpy(result.get(), str.data(), str.size());
        result[str.size()] = L'\0';
        return result;
    }

    /**
     * @brief Konvertiert eine UTF-8-Zeichenkette in eine wide C-Zeichenkette (UTF-16).
     * @param str Die UTF-8-kodierte Zeichenkette (z. B. app_name).
     * @return std::unique_ptr<fs::path::value_type[]> Die wide C-Zeichenkette oder nullptr bei Fehler.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> utf8_to_wide(std::string_view str) noexcept
    {
        if (str.empty())
            return make_c_string(std::wstring_view{});

        // MultiByteToWideChar erwartet int-Längen
        if (str.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            return nullptr;

        const int wide_len = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);

        if (wide_len <= 0)
            return nullptr;

        auto buffer = std::unique_ptr<wchar_t[]>(new (std::nothrow) wchar_t[wide_len]);

        if (!buffer)
            return nullptr;

        if (MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), buffer.get(), wide_len) != wide_len)
            return nullptr;

        return make_c_string(std::wstring_view{ buffer.get(), static_cast<std::size_t>(wide_len) });
    }

    /**
     * @brief Liest eine Umgebungsvariable über die wide API.
     *
     * Die wide API wird verwendet, damit auch Zeichen außerhalb der ANSI-Codepage
     * verlustfrei übernommen werden.
     *
     * @param name Der Name der Umgebungsvariable.
     * @return std::unique_ptr<fs::path::value_type[]> Der Wert der Variable oder nullptr, wenn sie nicht gesetzt ist.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> get_environment_variable(const wchar_t* name) noexcept
    {
        if (!name)
            return nullptr;

        const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);

        if (size == 0)
            return nullptr;

        auto buffer = std::unique_ptr<wchar_t[]>(new (std::nothrow) wchar_t[size]);

        if (!buffer)
            return nullptr;

        if (GetEnvironmentVariableW(name, buffer.get(), size) == 0)
            return nullptr;

        return make_c_string(std::wstring_view{ buffer.get(), size - 1 });
    }

    /**
     * @brief Hängt einen Unterpfad an eine wide C-Zeichenkette an und fügt bei Bedarf ein '\\' ein.
     * @param base Der Basis-Pfad.
     * @param leaf Der anzuhängende Pfadbestandteil.
     * @return std::unique_ptr<fs::path::value_type[]> Der zusammengesetzte Pfad oder nullptr bei Misserfolg.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> join_path(const wchar_t* base, std::wstring_view leaf) noexcept
    {
        if (!base)
            return nullptr;

        const std::wstring_view b{ base };
        const bool need_sep = !b.empty() && b.back() != L'\\' && b.back() != L'/'
                           && !leaf.empty() && leaf.front() != L'\\' && leaf.front() != L'/';

        auto result = std::unique_ptr<fs::path::value_type[]>(
            new (std::nothrow) fs::path::value_type[b.size() + (need_sep ? 1 : 0) + leaf.size() + 1]);

        if (!result)
            return nullptr;

        auto* out = result.get();
        if (b.size() > 0)
            std::wmemcpy(out, b.data(), b.size());
        out += b.size();
        if (need_sep)
            *out++ = L'\\';
        if (leaf.size() > 0)
            std::wmemcpy(out, leaf.data(), leaf.size());
        out += leaf.size();
        *out = L'\0';
        return result;
    }

    /**
     * @brief Liest eine Umgebungsvariable und hängt app_name (UTF-8) als wide an.
     * @param name Der Name der Umgebungsvariable.
     * @param app_name Der Name der Anwendung (UTF-8-kodiert).
     * @return std::unique_ptr<fs::path::value_type[]> Der zusammengesetzte Pfad oder nullptr bei Misserfolg.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> env_dir_with_app(const wchar_t* name, std::string_view app_name) noexcept
    {
        auto base = get_environment_variable(name);

        if (!base)
            return nullptr;

        auto wide_app = utf8_to_wide(app_name);

        if (!wide_app)
            return nullptr;

        return join_path(base.get(), std::wstring_view{ wide_app.get() });
    }
}

namespace pfadfinder
{
    std::unique_ptr<fs::path::value_type[]> default_system_environment::executable_path() const noexcept
    {
        // Wachstums-Schleife: GetModuleFileNameW trunkiert bei zu kleinem Puffer,
        // ein Rückgabewert == Puffergröße signalisiert das
        std::size_t buffer_size = MAX_PATH;

        for (;;)
        {
            auto buffer = std::unique_ptr<wchar_t[]>(new (std::nothrow) wchar_t[buffer_size]);

            if (!buffer)
                return nullptr;

            const DWORD len = GetModuleFileNameW(nullptr, buffer.get(), static_cast<DWORD>(buffer_size));

            if (len == 0)
                return nullptr;

            if (len < buffer_size)
                return make_c_string(std::wstring_view{ buffer.get(), len });

            if (buffer_size >= 32768)
                return nullptr;

            buffer_size *= 2;
        }
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::static_data_dir(std::basic_string_view<fs::path::value_type> exe_dir, [[maybe_unused]] std::string_view app_name) const noexcept
    {
        // exe_dir ist unter Windows bereits die wide Zeichenkette
        return make_c_string(exe_dir);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::data_dir([[maybe_unused]] std::basic_string_view<fs::path::value_type> exe_dir, std::string_view app_name) const noexcept
    {
        return env_dir_with_app(L"APPDATA", app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::user_config_dir([[maybe_unused]] std::basic_string_view<fs::path::value_type> exe_dir, std::string_view app_name) const noexcept
    {
        return env_dir_with_app(L"APPDATA", app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::cache_dir([[maybe_unused]] std::basic_string_view<fs::path::value_type> exe_dir, std::string_view app_name) const noexcept
    {
        auto result = env_dir_with_app(L"LOCALAPPDATA", app_name);

        if (!result)
            return nullptr;

        return join_path(result.get(), L"Cache");
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::log_dir([[maybe_unused]] std::basic_string_view<fs::path::value_type> exe_dir, std::string_view app_name) const noexcept
    {
        auto result = env_dir_with_app(L"LOCALAPPDATA", app_name);

        if (!result)
            return nullptr;

        return join_path(result.get(), L"Logs");
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::temp_dir(std::string_view app_name) const noexcept
    {
        return env_dir_with_app(L"TEMP", app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::home_dir() const noexcept
    {
        return get_environment_variable(L"USERPROFILE");
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::shared_config_dir(std::string_view app_name) const noexcept
    {
        return env_dir_with_app(L"ALLUSERSAPPDATA", app_name);
    }
}
