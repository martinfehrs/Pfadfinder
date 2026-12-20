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

    [[nodiscard]] default_system_environment::string_pointer get_environment_variable_wide(const wchar_t* name) noexcept
    {
        const DWORD size = GetEnvironmentVariableW(name, nullptr, 0);

        if (size == 0)
            return nullptr;

        auto buffer = default_system_environment::allocate_path(size);

        if (!buffer)
            return nullptr;

        if (GetEnvironmentVariableW(name, buffer.get(), size) == 0)
            return nullptr;

        return buffer;
    }

    [[nodiscard]] default_system_environment::string_pointer join_path(std::wstring_view base, std::wstring_view leaf) noexcept
    {
        const bool need_sep = !base.empty() && base.back() != L'\\' && base.back() != L'/'
                           && !leaf.empty() && leaf.front() != L'\\' && leaf.front() != L'/';

        auto result = default_system_environment::allocate_path(base.size() + (need_sep ? 1 : 0) + leaf.size() + 1);

        if (!result)
            return nullptr;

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

    [[nodiscard]] default_system_environment::string_pointer acp_to_wide(std::string_view str) noexcept
    {
        if (str.empty())
        {
            auto empty = default_system_environment::allocate_path(1);

            if (!empty)
                return nullptr;

            empty[0] = L'\0';
            return empty;
        }

        const int wide_len = MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);

        if (wide_len <= 0)
            return nullptr;

        auto buffer = default_system_environment::allocate_path(static_cast<std::size_t>(wide_len) + 1);

        if (!buffer)
            return nullptr;

        if (MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), buffer.get(), wide_len) != wide_len)
            return nullptr;

        buffer[wide_len] = L'\0';
        return buffer;
    }

    [[nodiscard]] default_system_environment::string_pointer env_path_with_app(const wchar_t* name, std::string_view app_name) noexcept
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
    default_system_environment::string_pointer default_system_environment::executable_path() const noexcept
    {
        std::size_t buffer_size = MAX_PATH;

        for (;;)
        {
            auto buffer = default_system_environment::allocate_path(buffer_size);

            if (!buffer)
                return nullptr;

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

    default_system_environment::string_pointer default_system_environment::static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, [[maybe_unused]] std::string_view app_name) const noexcept
    {
        auto result = default_system_environment::allocate_path(exe_dir.size() + 1);

        if (!result)
            return nullptr;

        if (exe_dir.size() > 0)
            std::wmemcpy(result.get(), exe_dir.data(), exe_dir.size());
        result[exe_dir.size()] = L'\0';
        return result;
    }

    default_system_environment::string_pointer default_system_environment::data_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return env_path_with_app(L"APPDATA", app_name);
    }

    default_system_environment::string_pointer default_system_environment::user_config_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        return env_path_with_app(L"APPDATA", app_name);
    }

    default_system_environment::string_pointer default_system_environment::cache_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        auto base = env_path_with_app(L"LOCALAPPDATA", app_name);

        if (!base)
            return nullptr;

        return join_path(base.get(), L"Cache");
    }

    default_system_environment::string_pointer default_system_environment::log_dir([[maybe_unused]] std::basic_string_view<default_system_environment::char_type> exe_dir, std::string_view app_name) const noexcept
    {
        auto base = env_path_with_app(L"LOCALAPPDATA", app_name);

        if (!base)
            return nullptr;

        return join_path(base.get(), L"Logs");
    }

    default_system_environment::string_pointer default_system_environment::temp_dir(std::string_view app_name) const noexcept
    {
        return env_path_with_app(L"TEMP", app_name);
    }

    default_system_environment::string_pointer default_system_environment::home_dir() const noexcept
    {
        return get_environment_variable_wide(L"USERPROFILE");
    }

    default_system_environment::string_pointer default_system_environment::shared_config_dir(std::string_view app_name) const noexcept
    {
        return env_path_with_app(L"ALLUSERSAPPDATA", app_name);
    }
}
