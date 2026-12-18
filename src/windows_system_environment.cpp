/**
 * @file
 * @brief Plattformspezifische Implementierung für Windows (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cwchar>
#include <filesystem>
#include <memory>
#include <new>
#include <optional>
#include <string>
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

        std::wmemcpy(result.get(), str.data(), str.size());
        result[str.size()] = L'\0';
        return result;
    }

    /**
     * @brief Konvertiert eine UTF-8-Zeichenkette nach UTF-16 (wide).
     * @param str Die UTF-8-kodierte Zeichenkette (z. B. app_name).
     * @return std::optional<std::wstring> Die wide Zeichenkette oder std::nullopt bei Fehler.
     */
    [[nodiscard]] std::optional<std::wstring> utf8_to_wide(std::string_view str) noexcept
    {
        try
        {
            if (str.empty())
                return std::wstring{};

            const int wide_len = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);

            if (wide_len <= 0)
                return std::nullopt;

            std::wstring result(static_cast<std::size_t>(wide_len), L'\0');

            if (MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), result.data(), wide_len) != wide_len)
                return std::nullopt;

            return result;
        }
        catch (...)
        {
            return std::nullopt;
        }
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
        try
        {
            const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);

            if (size == 0)
                return nullptr;

            std::wstring buffer(size - 1, L'\0');
            if (GetEnvironmentVariableW(name, buffer.data(), size) == 0)
                return nullptr;

            return make_c_string(buffer);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    /**
     * @brief Hängt einen Unterpfad an eine wide C-Zeichenkette an.
     * @param base Der Basis-Pfad.
     * @param leaf Der anzuhängende Pfadbestandteil.
     * @return std::unique_ptr<fs::path::value_type[]> Der zusammengesetzte Pfad oder nullptr bei Misserfolg.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> join_path(const wchar_t* base, std::wstring_view leaf) noexcept
    {
        try
        {
            return make_c_string(std::wstring{ base } + L"\\" + std::wstring{ leaf });
        }
        catch (...)
        {
            return nullptr;
        }
    }

    /**
     * @brief Liest eine Umgebungsvariable und hängt app_name (UTF-8) als wide an.
     * @param name Der Name der Umgebungsvariable.
     * @param app_name Der Name der Anwendung (UTF-8-kodiert).
     * @return std::unique_ptr<fs::path::value_type[]> Der zusammengesetzte Pfad oder nullptr bei Misserfolg.
     */
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> env_dir_with_app(const wchar_t* name, const char* app_name) noexcept
    {
        auto base = get_environment_variable(name);

        if (!base || !app_name)
            return nullptr;

        auto wide_app = utf8_to_wide(app_name);

        if (!wide_app.has_value())
            return nullptr;

        return join_path(base.get(), *wide_app);
    }
}

namespace pfadfinder
{
    std::unique_ptr<fs::path::value_type[]> default_system_environment::executable_path() const noexcept
    {
        try
        {
            // Wachstums-Schleife: GetModuleFileNameW trunkiert bei zu kleinem Puffer,
            // ein Rückgabewert == Puffergröße signalisiert das
            std::size_t buffer_size = MAX_PATH;
            std::wstring buffer;

            for (;;)
            {
                buffer.resize(buffer_size);
                const DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer_size));

                if (len == 0)
                    return nullptr;

                if (len < buffer_size)
                {
                    buffer.resize(len);
                    break;
                }

                if (buffer_size >= 32768)
                    return nullptr;

                buffer_size *= 2;
            }

            return make_c_string(buffer);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::static_data_dir(const fs::path::value_type* exe_dir, [[maybe_unused]] const char* app_name) const noexcept
    {
        try
        {
            if (!exe_dir)
                return nullptr;

            // exe_dir ist unter Windows bereits die wide C-Zeichenkette
            return make_c_string(exe_dir);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::data_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return env_dir_with_app(L"APPDATA", app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::user_config_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        return env_dir_with_app(L"APPDATA", app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::cache_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        auto result = env_dir_with_app(L"LOCALAPPDATA", app_name);

        if (!result)
            return nullptr;

        return join_path(result.get(), L"Cache");
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::log_dir([[maybe_unused]] const fs::path::value_type* exe_dir, const char* app_name) const noexcept
    {
        auto result = env_dir_with_app(L"LOCALAPPDATA", app_name);

        if (!result)
            return nullptr;

        return join_path(result.get(), L"Logs");
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::temp_dir(const char* app_name) const noexcept
    {
        return env_dir_with_app(L"TEMP", app_name);
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::home_dir() const noexcept
    {
        return get_environment_variable(L"USERPROFILE");
    }

    std::unique_ptr<fs::path::value_type[]> default_system_environment::shared_config_dir(const char* app_name) const noexcept
    {
        return env_dir_with_app(L"ALLUSERSAPPDATA", app_name);
    }
}
