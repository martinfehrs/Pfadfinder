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
#include <limits>
#include <memory>
#include <span>
#include <string_view>

#include <gsl/util>

module pfadfinder;

namespace
{
    using pfadfinder::default_system_environment;

    constexpr std::size_t max_path_length = static_cast<std::size_t>((std::numeric_limits<gsl::index>::max)() - 1);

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

        std::size_t total = base.size();
        if (total > max_path_length)
            return nullptr;
        if (need_sep)
        {
            if (total == max_path_length)
                return nullptr;
            ++total;
        }
        if (leaf.size() > max_path_length - total)
            return nullptr;
        total += leaf.size();

        auto result = default_system_environment::allocate_path(total + 1);

        if (!result)
            return nullptr;

        std::span<wchar_t> view{ result.get(), total + 1 };
        gsl::index offset = 0;
        const auto base_size = gsl::narrow_cast<gsl::index>(base.size());
        if (base_size > 0)
        {
            std::wmemcpy(&gsl::at(view, offset), base.data(), base.size());
            offset += base_size;
        }
        if (need_sep)
        {
            gsl::at(view, offset) = L'\\';
            ++offset;
        }
        const auto leaf_size = gsl::narrow_cast<gsl::index>(leaf.size());
        if (leaf_size > 0)
        {
            std::wmemcpy(&gsl::at(view, offset), leaf.data(), leaf.size());
            offset += leaf_size;
        }
        gsl::at(view, offset) = L'\0';
        return result;
    }

    [[nodiscard]] default_system_environment::string_pointer acp_to_wide(std::string_view str) noexcept
    {
        if (str.empty())
        {
            auto empty = default_system_environment::allocate_path(1);

            if (!empty)
                return nullptr;

            std::span<wchar_t> view{ empty.get(), 1 };
            gsl::at(view, 0) = L'\0';
            return empty;
        }

        const int wide_len = MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);

        if (wide_len <= 0)
            return nullptr;

        const auto wide_size = static_cast<std::size_t>(wide_len);
        if (wide_size > max_path_length)
            return nullptr;

        auto buffer = default_system_environment::allocate_path(wide_size + 1);

        if (!buffer)
            return nullptr;

        if (MultiByteToWideChar(CP_ACP, 0, str.data(), static_cast<int>(str.size()), buffer.get(), wide_len) != wide_len)
            return nullptr;

        std::span<wchar_t> view{ buffer.get(), wide_size + 1 };
        gsl::at(view, gsl::narrow_cast<gsl::index>(wide_size)) = L'\0';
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
        constexpr std::size_t max_buffer_size = 32768;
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
                std::span<wchar_t> view{ buffer.get(), buffer_size };
                gsl::at(view, gsl::narrow_cast<gsl::index>(len)) = L'\0';
                return buffer;
            }

            if (buffer_size >= max_buffer_size)
                return nullptr;

            buffer_size *= 2;
        }
    }

    default_system_environment::string_pointer default_system_environment::static_data_dir(std::basic_string_view<default_system_environment::char_type> exe_dir, [[maybe_unused]] std::string_view app_name) const noexcept
    {
        if (exe_dir.size() > max_path_length)
            return nullptr;

        auto result = default_system_environment::allocate_path(exe_dir.size() + 1);

        if (!result)
            return nullptr;

        std::span<wchar_t> view{ result.get(), exe_dir.size() + 1 };
        if (exe_dir.size() > 0)
            std::wmemcpy(&gsl::at(view, 0), exe_dir.data(), exe_dir.size());
        gsl::at(view, gsl::narrow_cast<gsl::index>(exe_dir.size())) = L'\0';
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
