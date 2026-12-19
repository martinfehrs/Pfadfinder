/**
 * @file macos_environment_tests.cpp
 * @brief Integrationstests für macos_system_environment
 * @author Martin Fehrs
 */

#include <filesystem>
#include <optional>
#include <string>

#include <unistd.h>

#include <catch2/catch_all.hpp>

import env_guard;
import pfadfinder;

namespace fs = std::filesystem;

TEST_CASE("macos_system_environment::executable_path returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_path = backend.executable_path();

    REQUIRE(exe_path != nullptr);
    const fs::path exe_p{ exe_path.get() };
    REQUIRE_FALSE(exe_p.empty());
    REQUIRE(exe_p.is_absolute());
    REQUIRE(exe_p.filename() == "test_pfadfinder");
}

TEST_CASE("macos_system_environment::static_data_dir returns correct path for CLI")
{
    pfadfinder::default_system_environment backend;
    // CLI-App: exe_dir ist nicht in einem Bundle
    auto exe_dir = fs::path("/usr/local/bin");
    auto app_name = std::string("test_app");

    auto static_dir = backend.static_data_dir(exe_dir.c_str(), app_name.c_str());
    // Für CLI-Apps: parent_path()/share/app_name
    REQUIRE(static_dir != nullptr);
    REQUIRE(fs::path{ static_dir.get() } == fs::path("/usr/local/share/test_app"));
}

TEST_CASE("macos_system_environment::static_data_dir returns correct path for bundle")
{
    pfadfinder::default_system_environment backend;
    // Bundle-App: exe_dir enthält Contents/MacOS
    auto exe_dir = fs::path("/Applications/TestApp.app/Contents/MacOS");
    auto app_name = std::string("test_app");

    auto static_dir = backend.static_data_dir(exe_dir.c_str(), app_name.c_str());
    // Für Bundles: Contents/MacOS/../Resources/app_name
    REQUIRE(static_dir != nullptr);
    REQUIRE(fs::path{ static_dir.get() } == fs::path("/Applications/TestApp.app/Contents/Resources/test_app"));
}

TEST_CASE("macos_system_environment::data_dir returns correct path for CLI")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/local/bin");
    auto app_name = std::string("test_app");

    auto data_dir = backend.data_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für CLI-Apps: ~/.local/share/app_name
    auto expected = fs::path(home) / ".local" / "share" / "test_app";
    REQUIRE(data_dir != nullptr);
    REQUIRE(fs::path{ data_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::data_dir returns correct path for bundle")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/Applications/TestApp.app/Contents/MacOS");
    auto app_name = std::string("test_app");

    auto data_dir = backend.data_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für Bundles: ~/Library/Application Support/app_name
    auto expected = fs::path(home) / "Library" / "Application Support" / "test_app";
    REQUIRE(data_dir != nullptr);
    REQUIRE(fs::path{ data_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::user_config_dir returns correct path for CLI")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/local/bin");
    auto app_name = std::string("test_app");

    auto config_dir = backend.user_config_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für CLI-Apps: ~/.config/app_name
    auto expected = fs::path(home) / ".config" / "test_app";
    REQUIRE(config_dir != nullptr);
    REQUIRE(fs::path{ config_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::user_config_dir returns correct path for bundle")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/Applications/TestApp.app/Contents/MacOS");
    auto app_name = std::string("test_app");

    auto config_dir = backend.user_config_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für Bundles: ~/Library/Preferences/app_name
    auto expected = fs::path(home) / "Library" / "Preferences" / "test_app";
    REQUIRE(config_dir != nullptr);
    REQUIRE(fs::path{ config_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::cache_dir returns correct path for CLI")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/local/bin");
    auto app_name = std::string("test_app");

    auto cache_dir = backend.cache_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für CLI-Apps: ~/.cache/app_name
    auto expected = fs::path(home) / ".cache" / "test_app";
    REQUIRE(cache_dir != nullptr);
    REQUIRE(fs::path{ cache_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::cache_dir returns correct path for bundle")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/Applications/TestApp.app/Contents/MacOS");
    auto app_name = std::string("test_app");

    auto cache_dir = backend.cache_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für Bundles: ~/Library/Caches/app_name
    auto expected = fs::path(home) / "Library" / "Caches" / "test_app";
    REQUIRE(cache_dir != nullptr);
    REQUIRE(fs::path{ cache_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::log_dir returns correct path for CLI")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/local/bin");
    auto app_name = std::string("test_app");

    auto log_dir = backend.log_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für CLI-Apps: ~/.local/state/app_name/log
    auto expected = fs::path(home) / ".local" / "state" / "test_app" / "log";
    REQUIRE(log_dir != nullptr);
    REQUIRE(fs::path{ log_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::log_dir returns correct path for bundle")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/Applications/TestApp.app/Contents/MacOS");
    auto app_name = std::string("test_app");

    auto log_dir = backend.log_dir(exe_dir.c_str(), app_name.c_str());

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    // Für Bundles: ~/Library/Logs/app_name
    auto expected = fs::path(home) / "Library" / "Logs" / "test_app";
    REQUIRE(log_dir != nullptr);
    REQUIRE(fs::path{ log_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::temp_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto temp_dir = backend.temp_dir(app_name.c_str());

    auto expected = fs::temp_directory_path() / "test_app";
    REQUIRE(temp_dir != nullptr);
    REQUIRE(fs::path{ temp_dir.get() } == expected);
}

TEST_CASE("macos_system_environment::home_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto home_dir = backend.home_dir();

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    REQUIRE(home_dir != nullptr);
    REQUIRE(fs::path{ home_dir.get() } == fs::path(home));
}

TEST_CASE("macos_system_environment::shared_config_dir returns /Library/Preferences path")
{
    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto shared_config_dir = backend.shared_config_dir(app_name.c_str());
    REQUIRE(shared_config_dir != nullptr);
    REQUIRE(fs::path{ shared_config_dir.get() } == fs::path("/Library/Preferences/test_app"));
}

TEST_CASE("macos_system_environment::home_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.home_dir();
    REQUIRE(result == nullptr);
}

TEST_CASE("macos_system_environment::data_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.data_dir(fs::path("/usr/local/bin").c_str(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("macos_system_environment::user_config_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.user_config_dir(fs::path("/usr/local/bin").c_str(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("macos_system_environment::cache_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.cache_dir(fs::path("/usr/local/bin").c_str(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("macos_system_environment::log_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.log_dir(fs::path("/usr/local/bin").c_str(), "test_app");
    REQUIRE(result == nullptr);
}
