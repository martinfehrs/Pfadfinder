/**
 * @file
 * @brief Plattformspezifische Implementierung für Windows (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstring>
#include <filesystem>
#include <memory>
#include <new>
#include <string>
#include <string_view>

module pfadfinder;

namespace fs = std::filesystem;

namespace
{
    /**
     * @brief Kopiert eine Zeichenkette in einen dynamisch alloziierten, nullterminierten Puffer.
     * @param str Die zu kopierende Zeichenkette.
     * @return std::unique_ptr<char[]> Der alloziierte Puffer oder nullptr bei Speicherfehler.
     */
    [[nodiscard]] std::unique_ptr<char[]> make_c_string(std::string_view str) noexcept
    {
        auto result = std::unique_ptr<char[]>(new (std::nothrow) char[str.size() + 1]);

        if (!result)
            return nullptr;

        std::memcpy(result.get(), str.data(), str.size());
        result[str.size()] = '\0';
        return result;
    }

    /**
     * @brief Liest eine Umgebungsvariable als C-Zeichenkette.
     * @param name Der Name der Umgebungsvariable.
     * @return std::unique_ptr<char[]> Der Wert der Variable oder nullptr, wenn sie nicht gesetzt ist.
     */
    [[nodiscard]] std::unique_ptr<char[]> get_environment_variable(const char* name) noexcept
    {
        try
        {
            const DWORD size = GetEnvironmentVariableA(name, nullptr, 0);

            if (size == 0)
                return nullptr;

            std::string buffer(size - 1, '\0');
            if (GetEnvironmentVariableA(name, buffer.data(), size) == 0)
                return nullptr;

            return make_c_string(buffer);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    /**
     * @brief Hängt einen Unterpfad an eine C-Zeichenkette an.
     * @param base Der Basis-Pfad.
     * @param leaf Der anzuhängende Pfadbestandteil.
     * @return std::unique_ptr<char[]> Der zusammengesetzte Pfad oder nullptr bei Misserfolg.
     */
    [[nodiscard]] std::unique_ptr<char[]> join_path(const char* base, std::string_view leaf) noexcept
    {
        try
        {
            return make_c_string(std::string{ base } + "\\" + std::string{ leaf });
        }
        catch (...)
        {
            return nullptr;
        }
    }
}

namespace pfadfinder
{
    std::unique_ptr<char[]> default_system_environment::executable_path() const noexcept
    {
        try
        {
            // Wachstums-Schleife: GetModuleFileNameW trunkiert bei zu kleinem Puffer,
            // der Rückgabewert == Puffergröße signalisiert das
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

            // wide nach UTF-8 konvertieren
            const int utf8_len = WideCharToMultiByte(CP_UTF8, 0, buffer.data(), static_cast<int>(buffer.size()), nullptr, 0, nullptr, nullptr);

            if (utf8_len <= 0)
                return nullptr;

            auto result = std::unique_ptr<char[]>(new (std::nothrow) char[utf8_len + 1]);

            if (!result)
                return nullptr;

            const int written = WideCharToMultiByte(CP_UTF8, 0, buffer.data(), static_cast<int>(buffer.size()), result.get(), utf8_len, nullptr, nullptr);

            if (written != utf8_len)
                return nullptr;

            result[utf8_len] = '\0';
            return result;
        }
        catch (...)
        {
            return nullptr;
        }
    }

    std::unique_ptr<char[]> default_system_environment::static_data_dir(const fs::path& exe_dir, [[maybe_unused]] const std::string& app_name) const noexcept
    {
        try
        {
            return make_c_string(exe_dir.string());
        }
        catch (...)
        {
            return nullptr;
        }
    }

    std::unique_ptr<char[]> default_system_environment::data_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const noexcept
    {
        auto appdata = get_environment_variable("APPDATA");

        if (!appdata)
            return nullptr;

        return join_path(appdata.get(), app_name);
    }

    std::unique_ptr<char[]> default_system_environment::user_config_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const noexcept
    {
        auto appdata = get_environment_variable("APPDATA");

        if (!appdata)
            return nullptr;

        return join_path(appdata.get(), app_name);
    }

    std::unique_ptr<char[]> default_system_environment::cache_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const noexcept
    {
        auto localappdata = get_environment_variable("LOCALAPPDATA");

        if (!localappdata)
            return nullptr;

        auto result = join_path(localappdata.get(), app_name);

        if (!result)
            return nullptr;

        return join_path(result.get(), "Cache");
    }

    std::unique_ptr<char[]> default_system_environment::log_dir([[maybe_unused]] const fs::path& exe_dir, const std::string& app_name) const noexcept
    {
        auto localappdata = get_environment_variable("LOCALAPPDATA");

        if (!localappdata)
            return nullptr;

        auto result = join_path(localappdata.get(), app_name);

        if (!result)
            return nullptr;

        return join_path(result.get(), "Logs");
    }

    std::unique_ptr<char[]> default_system_environment::temp_dir(const std::string& app_name) const noexcept
    {
        auto temp = get_environment_variable("TEMP");

        if (!temp)
            return nullptr;

        return join_path(temp.get(), app_name);
    }

    std::unique_ptr<char[]> default_system_environment::home_dir() const noexcept
    {
        return get_environment_variable("USERPROFILE");
    }

    std::unique_ptr<char[]> default_system_environment::shared_config_dir(const std::string& app_name) const noexcept
    {
        auto allusersappdata = get_environment_variable("ALLUSERSAPPDATA");

        if (!allusersappdata)
            return nullptr;

        return join_path(allusersappdata.get(), app_name);
    }
}
