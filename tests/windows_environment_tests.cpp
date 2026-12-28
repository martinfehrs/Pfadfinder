/**
 * @file windows_environment_tests.cpp
 * @brief Integrationsprüfungen für windows_system_environment
 * @author Martin Fehrs
 */

#include <filesystem>
#include <optional>
#include <string>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <catch2/catch_all.hpp>

import env_guard;
import pfadfinder;

namespace fs = std::filesystem;

TEST_CASE("windows_system_environment::executable_path returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_path = backend.executable_path();

    REQUIRE(exe_path != nullptr);
    const fs::path exe_p{ exe_path.get() };
    REQUIRE_FALSE(exe_p.empty());
    REQUIRE(exe_p.is_absolute());
    REQUIRE(exe_p.filename() == "test_pfadfinder.exe");
}

TEST_CASE("windows_system_environment::static_data_dir returns executable directory")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto static_dir = backend.static_data_dir(exe_dir.native(), app_name);
    // Unter Windows: Gleich dem Binärverzeichnis
    REQUIRE(fs::path{ static_dir.get() } == exe_dir);
}

TEST_CASE("windows_system_environment::data_dir returns APPDATA path")
{
    DWORD size = GetEnvironmentVariableA("APPDATA", nullptr, 0);
    if (size == 0)
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto data_dir = backend.data_dir(exe_dir.native(), app_name);

    std::string buffer(size - 1, '\0');
    GetEnvironmentVariableA("APPDATA", buffer.data(), size);

    auto expected = fs::path(buffer) / "test_app";
    REQUIRE(data_dir != nullptr);
    REQUIRE(fs::path{ data_dir.get() } == expected);
}

TEST_CASE("windows_system_environment::user_config_dir returns APPDATA path")
{
    DWORD size = GetEnvironmentVariableA("APPDATA", nullptr, 0);
    if (size == 0)
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto config_dir = backend.user_config_dir(exe_dir.native(), app_name);

    std::string buffer(size - 1, '\0');
    GetEnvironmentVariableA("APPDATA", buffer.data(), size);

    auto expected = fs::path(buffer) / "test_app";
    REQUIRE(config_dir != nullptr);
    REQUIRE(fs::path{ config_dir.get() } == expected);
}

TEST_CASE("windows_system_environment::cache_dir returns LOCALAPPDATA path with Cache subdirectory")
{
    DWORD size = GetEnvironmentVariableA("LOCALAPPDATA", nullptr, 0);
    if (size == 0)
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto cache_dir = backend.cache_dir(exe_dir.native(), app_name);

    std::string buffer(size - 1, '\0');
    GetEnvironmentVariableA("LOCALAPPDATA", buffer.data(), size);

    auto expected = fs::path(buffer) / "test_app" / "Cache";
    REQUIRE(cache_dir != nullptr);
    REQUIRE(fs::path{ cache_dir.get() } == expected);
}

TEST_CASE("windows_system_environment::log_dir returns LOCALAPPDATA path with Logs subdirectory")
{
    DWORD size = GetEnvironmentVariableA("LOCALAPPDATA", nullptr, 0);
    if (size == 0)
        return;

    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("C:/Program Files/MyApp");
    auto app_name = std::string("test_app");

    auto log_dir = backend.log_dir(exe_dir.native(), app_name);

    std::string buffer(size - 1, '\0');
    GetEnvironmentVariableA("LOCALAPPDATA", buffer.data(), size);

    auto expected = fs::path(buffer) / "test_app" / "Logs";
    REQUIRE(log_dir != nullptr);
    REQUIRE(fs::path{ log_dir.get() } == expected);
}

TEST_CASE("windows_system_environment::temp_dir returns TEMP path with app subdirectory")
{
    DWORD size = GetEnvironmentVariableA("TEMP", nullptr, 0);
    if (size == 0)
        return;

    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto temp_dir = backend.temp_dir(app_name);

    std::string buffer(size - 1, '\0');
    GetEnvironmentVariableA("TEMP", buffer.data(), size);

    auto expected = fs::path(buffer) / "test_app";
    REQUIRE(temp_dir != nullptr);
    REQUIRE(fs::path{ temp_dir.get() } == expected);
}

TEST_CASE("windows_system_environment::home_dir returns USERPROFILE path")
{
    DWORD size = GetEnvironmentVariableA("USERPROFILE", nullptr, 0);
    if (size == 0)
        return;

    pfadfinder::default_system_environment backend;
    auto home_dir = backend.home_dir();

    std::string buffer(size - 1, '\0');
    GetEnvironmentVariableA("USERPROFILE", buffer.data(), size);

    REQUIRE(home_dir != nullptr);
    REQUIRE(fs::path{ home_dir.get() } == fs::path(buffer));
}

TEST_CASE("windows_system_environment::shared_config_dir returns ALLUSERSAPPDATA path")
{
    DWORD size = GetEnvironmentVariableA("ALLUSERSAPPDATA", nullptr, 0);
    if (size == 0)
        return;

    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto shared_config_dir = backend.shared_config_dir(app_name);

    std::string buffer(size - 1, '\0');
    GetEnvironmentVariableA("ALLUSERSAPPDATA", buffer.data(), size);

    auto expected = fs::path(buffer) / "test_app";
    REQUIRE(shared_config_dir != nullptr);
    REQUIRE(fs::path{ shared_config_dir.get() } == expected);
}

TEST_CASE("windows_system_environment::home_dir returns nullopt when USERPROFILE is not set")
{
    pfadfinder::test::env_guard guard("USERPROFILE");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.home_dir();
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::data_dir returns nullopt when APPDATA is not set")
{
    pfadfinder::test::env_guard guard("APPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.data_dir(fs::path("C:/Program Files/MyApp").native(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::user_config_dir returns nullopt when APPDATA is not set")
{
    pfadfinder::test::env_guard guard("APPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.user_config_dir(fs::path("C:/Program Files/MyApp").native(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::cache_dir returns nullopt when LOCALAPPDATA is not set")
{
    pfadfinder::test::env_guard guard("LOCALAPPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.cache_dir(fs::path("C:/Program Files/MyApp").native(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::log_dir returns nullopt when LOCALAPPDATA is not set")
{
    pfadfinder::test::env_guard guard("LOCALAPPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.log_dir(fs::path("C:/Program Files/MyApp").native(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::temp_dir returns nullopt when TEMP is not set")
{
    pfadfinder::test::env_guard guard("TEMP");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.temp_dir("test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("windows_system_environment::shared_config_dir returns nullopt when ALLUSERSAPPDATA is not set")
{
    pfadfinder::test::env_guard guard("ALLUSERSAPPDATA");
    guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.shared_config_dir("test_app");
    REQUIRE(result == nullptr);
}
