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
#include <memory>
#include <string_view>

module pfadfinder;

namespace
{
    using pfadfinder::default_system_environment;

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> get_environment_variable_wide(const wchar_t* name)
    {
        const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);

        if (size == 0)
            return nullptr;

        auto buffer = default_system_environment::allocate_path(size);
        if (GetEnvironmentVariableW(name, buffer.get(), size) == 0)
            return nullptr;

        return buffer;
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> join_path(std::wstring_view base, std::wstring_view leaf)
    {
        const bool need_sep = !base.empty() && base.back() != L'\\' && base.back() != L'/'
                           && !leaf.empty() && leaf.front() != L'\\' && leaf.front() != L'/';

        auto result = default_system_environment::allocate_path(base.size() + (need_sep ? 1 : 0) + leaf.size() + 1);

        std::size_t offset = 0;
        if (base.size() > 0)
        {
            std::wmemcpy(&result[offset], base.data(), base.size());
            offset += base.size();
        }
        if (need_sep)
            result[offset++] = L'\\';
        if (leaf.size() > 0)
        {
            std::wmemcpy(&result[offset], leaf.data(), leaf.size());
            offset += leaf.size();
        }
        result[offset] = L'\0';
        return result;
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> acp_to_wide(std::string_view str)
    {
        if (str.empty())
        {
            auto empty = default_system_environment::allocate_path(1);
            empty[0] = L'\0';
            return empty;
        }

        const int wide_len = MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);

        if (wide_len <= 0)
            return nullptr;

        auto buffer = default_system_environment::allocate_path(static_cast<std::size_t>(wide_len) + 1);
        if (MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), buffer.get(), wide_len) != wide_len)
            return nullptr;

        buffer[wide_len] = L'\0';
        return buffer;
    }

    [[nodiscard]] std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> env_path_with_app(const wchar_t* name, std::string_view app_name)
    {
        auto base = get_environment_variable_wide(name);

        if (!base)
            return nullptr;

        auto wide_app = acp_to_wide(app_name);

        if (!wide_app)
            return nullptr;

        return join_path(base.get(), wide_app.get());
    }
}

namespace pfadfinder
{
    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::executable_path() const
    {
        std::size_t buffer_size = MAX_PATH;

        for (;;)
        {
            auto buffer = default_system_environment::allocate_path(buffer_size);
            const DWORD len = GetModuleFileNameW(nullptr, buffer.get(), static_cast<DWORD>(buffer_size));

            if (len == 0)
                return nullptr;

            if (len < buffer_size)
            {
                buffer[len] = L'\0';
                return buffer;
            }

            if (buffer_size >= 32768)
                return nullptr;

            buffer_size *= 2;
        }
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, [[maybe_unused]] std::string_view app_name) const
    {
        auto result = default_system_environment::allocate_path(exe_dir.size() + 1);

        if (exe_dir.size() > 0)
            std::wmemcpy(result.get(), exe_dir.data(), exe_dir.size());
        result[exe_dir.size()] = L'\0';
        return result;
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::data_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return env_path_with_app(L"APPDATA", app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::user_config_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        return env_path_with_app(L"APPDATA", app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::cache_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        auto base = env_path_with_app(L"LOCALAPPDATA", app_name);

        if (!base)
            return nullptr;

        return join_path(base.get(), L"Cache");
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::log_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const
    {
        auto base = env_path_with_app(L"LOCALAPPDATA", app_name);

        if (!base)
            return nullptr;

        return join_path(base.get(), L"Logs");
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::temp_dir(std::string_view app_name) const
    {
        return env_path_with_app(L"TEMP", app_name);
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::home_dir() const
    {
        return get_environment_variable_wide(L"USERPROFILE");
    }

    std::unique_ptr<default_system_environment::char_type[], default_system_environment::path_deleter> default_system_environment::shared_config_dir(std::string_view app_name) const
    {
        return env_path_with_app(L"ALLUSERSAPPDATA", app_name);
    }
}
