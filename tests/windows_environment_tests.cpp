/**
 * @file windows_environment_tests.cpp
 * @brief Integrationstests für windows_system_environment
 * @author Martin Fehrs
 */

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <catch2/catch_all.hpp>

import env_guard;
import pfadfinder;

namespace fs = std::filesystem;

namespace
{
    // Liest eine Umgebungsvariable über die wide API als fs::path
    [[nodiscard]] std::optional<fs::path> env_var_as_path(const wchar_t* wname)
    {
        const DWORD size = GetEnvironmentVariableW(wname, nullptr, 0);
        if (size == 0)
            return std::nullopt;

        std::wstring buffer(size - 1, L'\0');
        GetEnvironmentVariableW(wname, buffer.data(), size);
        return fs::path{ buffer };
    }

    // Wandelt die C-Zeichenkette des Backends direkt in einen fs::path um
    // (unter Windows ist fs::path::value_type == wchar_t)
    [[nodiscard]] fs::path backend_result_as_path(const std::unique_ptr<fs::path::value_type[]>& str)
    {
        return fs::path{ str.get() };
    }
}

TEST_CASE("windows_system_environment::executable_path returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_path = backend.executable_path();

    REQUIRE(exe_path != nullptr);
    const fs::path exe_p = backend_result_as_path(exe_path);
    REQUIRE_FALSE(exe_p.empty());
    REQUIRE(exe_p.is_absolute());
    REQUIRE(exe_p.filename() == "test_pfadfinder.exe");
}

TEST_CASE("windows_system_environment::static_data_dir returns executable directory")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto static_dir = backend.static_data_dir(exe_dir.c_str(), app_name.c_str());
    // Unter Windows: Gleich dem Binärverzeichnis
    REQUIRE(static_dir != nullptr);
    REQUIRE(backend_result_as_path(static_dir) == exe_dir);
}

TEST_CASE("windows_system_environment::data_dir returns APPDATA path")
{
    auto appdata = env_var_as_path(L"APPDATA");
    if (!appdata.has_value())
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto data_dir = backend.data_dir(exe_dir.c_str(), app_name.c_str());

    auto expected = *appdata / "test_app";
    REQUIRE(data_dir != nullptr);
    REQUIRE(backend_result_as_path(data_dir) == expected);
}

TEST_CASE("windows_system_environment::user_config_dir returns APPDATA path")
{
    auto appdata = env_var_as_path(L"APPDATA");
    if (!appdata.has_value())
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto config_dir = backend.user_config_dir(exe_dir.c_str(), app_name.c_str());

    auto expected = *appdata / "test_app";
    REQUIRE(config_dir != nullptr);
    REQUIRE(backend_result_as_path(config_dir) == expected);
}

TEST_CASE("windows_system_environment::cache_dir returns LOCALAPPDATA path with Cache subdirectory")
{
    auto localappdata = env_var_as_path(L"LOCALAPPDATA");
    if (!localappdata.has_value())
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto cache_dir = backend.cache_dir(exe_dir.c_str(), app_name.c_str());

    auto expected = *localappdata / "test_app" / "Cache";
    REQUIRE(cache_dir != nullptr);
    REQUIRE(backend_result_as_path(cache_dir) == expected);
}

TEST_CASE("windows_system_environment::log_dir returns LOCALAPPDATA path with Logs subdirectory")
{
    auto localappdata = env_var_as_path(L"LOCALAPPDATA");
    if (!localappdata.has_value())
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto log_dir = backend.log_dir(exe_dir.c_str(), app_name.c_str());

    auto expected = *localappdata / "test_app" / "Logs";
    REQUIRE(log_dir != nullptr);
    REQUIRE(backend_result_as_path(log_dir) == expected);
}

TEST_CASE("windows_system_environment::temp_dir returns TEMP path with app subdirectory")
{
    auto temp = env_var_as_path(L"TEMP");
    if (!temp.has_value())
        return;

    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto temp_dir = backend.temp_dir(app_name.c_str());

    auto expected = *temp / "test_app";
    REQUIRE(temp_dir != nullptr);
    REQUIRE(backend_result_as_path(temp_dir) == expected);
}

TEST_CASE("windows_system_environment::home_dir returns USERPROFILE path")
{
    auto userprofile = env_var_as_path(L"USERPROFILE");
    if (!userprofile.has_value())
        return;

    pfadfinder::default_system_environment backend;
    auto home_dir = backend.home_dir();

    REQUIRE(home_dir != nullptr);
    REQUIRE(backend_result_as_path(home_dir) == *userprofile);
}

TEST_CASE("windows_system_environment::shared_config_dir returns ALLUSERSAPPDATA path")
{
    auto allusersappdata = env_var_as_path(L"ALLUSERSAPPDATA");
    if (!allusersappdata.has_value())
        return;

    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto shared_config_dir = backend.shared_config_dir(app_name.c_str());

    auto expected = *allusersappdata / "test_app";
    REQUIRE(shared_config_dir != nullptr);
    REQUIRE(backend_result_as_path(shared_config_dir) == expected);
}

TEST_CASE("windows_system_environment::home_dir returns nullptr when USERPROFILE is not set")
{
    pfadfinder::test::env_guard guard("USERPROFILE");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.home_dir();
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::data_dir returns nullptr when APPDATA is not set")
{
    pfadfinder::test::env_guard guard("APPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.data_dir(fs::path("C:/Program Files/MyApp").c_str(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::user_config_dir returns nullptr when APPDATA is not set")
{
    pfadfinder::test::env_guard guard("APPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.user_config_dir(fs::path("C:/Program Files/MyApp").c_str(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::cache_dir returns nullptr when LOCALAPPDATA is not set")
{
    pfadfinder::test::env_guard guard("LOCALAPPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.cache_dir(fs::path("C:/Program Files/MyApp").c_str(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::log_dir returns nullptr when LOCALAPPDATA is not set")
{
    pfadfinder::test::env_guard guard("LOCALAPPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.log_dir(fs::path("C:/Program Files/MyApp").c_str(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::temp_dir returns nullptr when TEMP is not set")
{
    pfadfinder::test::env_guard guard("TEMP");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.temp_dir("test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::shared_config_dir returns nullptr when ALLUSERSAPPDATA is not set")
{
    pfadfinder::test::env_guard guard("ALLUSERSAPPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.shared_config_dir("test_app");
    REQUIRE(result == nullptr);
}
