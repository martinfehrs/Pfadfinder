/**
 * @file linux_environment_tests.cpp
 * @brief Integrationsprüfungen für linux_system_environment
 * @author Martin Fehrs
 */

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>

#include <unistd.h>

#include <catch2/catch_all.hpp>

import env_guard;
import pfadfinder;

namespace fs = std::filesystem;

TEST_CASE("linux_system_environment::executable_path returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_path = backend.executable_path();

    REQUIRE(exe_path != nullptr);
    const fs::path exe_p{ exe_path.get() };
    REQUIRE_FALSE(exe_p.empty());
    REQUIRE(exe_p.is_absolute());
    REQUIRE(exe_p.filename() == "test_pfadfinder");
}

TEST_CASE("linux_system_environment::static_data_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/bin");
    auto app_name = std::string("test_app");

    auto static_dir = backend.static_data_dir(exe_dir.native(), app_name);
    REQUIRE(fs::path{ static_dir.get() } == fs::path("/usr/share/test_app"));
}

TEST_CASE("linux_system_environment::data_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/bin");
    auto app_name = std::string("test_app");

    auto data_dir = backend.data_dir(exe_dir.native(), app_name);

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    auto expected = fs::path(home) / ".local" / "share" / "test_app";
    REQUIRE(data_dir != nullptr);
    REQUIRE(fs::path{ data_dir.get() } == expected);
}

TEST_CASE("linux_system_environment::user_config_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/bin");
    auto app_name = std::string("test_app");

    auto config_dir = backend.user_config_dir(exe_dir.native(), app_name);

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    auto expected = fs::path(home) / ".config" / "test_app";
    REQUIRE(config_dir != nullptr);
    REQUIRE(fs::path{ config_dir.get() } == expected);
}

TEST_CASE("linux_system_environment::cache_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/bin");
    auto app_name = std::string("test_app");

    auto cache_dir = backend.cache_dir(exe_dir.native(), app_name);

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    auto expected = fs::path(home) / ".cache" / "test_app";
    REQUIRE(cache_dir != nullptr);
    REQUIRE(fs::path{ cache_dir.get() } == expected);
}

TEST_CASE("linux_system_environment::log_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto exe_dir = fs::path("/usr/bin");
    auto app_name = std::string("test_app");

    auto log_dir = backend.log_dir(exe_dir.native(), app_name);

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    auto expected = fs::path(home) / ".local" / "state" / "test_app" / "log";
    REQUIRE(log_dir != nullptr);
    REQUIRE(fs::path{ log_dir.get() } == expected);
}

TEST_CASE("linux_system_environment::temp_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto temp_dir = backend.temp_dir(app_name);

    auto expected = fs::temp_directory_path() / "test_app";
    REQUIRE(temp_dir != nullptr);
    REQUIRE(fs::path{ temp_dir.get() } == expected);
}

TEST_CASE("linux_system_environment::temp_dir falls back to /tmp when no temp variable is set")
{
    pfadfinder::test::env_guard tmpdir_guard("TMPDIR");
    pfadfinder::test::env_guard tmp_guard("TMP");
    pfadfinder::test::env_guard temp_guard("TEMP");
    pfadfinder::test::env_guard tempdir_guard("TEMPDIR");
    tmpdir_guard.unset();
    tmp_guard.unset();
    temp_guard.unset();
    tempdir_guard.unset();

    pfadfinder::default_system_environment backend;
    auto temp_dir = backend.temp_dir("test_app");

    REQUIRE(temp_dir != nullptr);
    REQUIRE(fs::path{ temp_dir.get() } == fs::path("/tmp/test_app"));
}

TEST_CASE("linux_system_environment::temp_dir rejects an invalid first temp variable")
{
    pfadfinder::test::env_guard tmpdir_guard("TMPDIR");
    pfadfinder::test::env_guard tmp_guard("TMP");
    REQUIRE(::setenv("TMPDIR", "/dev/null", 1) == 0);
    REQUIRE(::setenv("TMP", "/tmp", 1) == 0);

    pfadfinder::default_system_environment backend;
    auto temp_dir = backend.temp_dir("test_app");

    REQUIRE(temp_dir == nullptr);
}

TEST_CASE("linux_system_environment::home_dir returns correct path")
{
    pfadfinder::default_system_environment backend;
    auto home_dir = backend.home_dir();

    const char* home = std::getenv("HOME");
    REQUIRE(home != nullptr);

    REQUIRE(home_dir != nullptr);
    REQUIRE(fs::path{ home_dir.get() } == fs::path(home));
}

TEST_CASE("linux_system_environment::shared_config_dir returns /etc path")
{
    pfadfinder::default_system_environment backend;
    auto app_name = std::string("test_app");

    auto shared_config_dir = backend.shared_config_dir(app_name);
    REQUIRE(shared_config_dir != nullptr);
    REQUIRE(fs::path{ shared_config_dir.get() } == fs::path("/etc/test_app"));
}

TEST_CASE("linux_system_environment::home_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.home_dir();
    REQUIRE(result == nullptr);
}

TEST_CASE("linux_system_environment::data_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.data_dir(fs::path("/usr/bin").native(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("linux_system_environment::user_config_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.user_config_dir(fs::path("/usr/bin").native(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("linux_system_environment::cache_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.cache_dir(fs::path("/usr/bin").native(), "test_app");
    REQUIRE(result == nullptr);
}

TEST_CASE("linux_system_environment::log_dir returns nullopt when HOME is not set")
{
    pfadfinder::test::env_guard home_guard("HOME");
    home_guard.unset();

    pfadfinder::default_system_environment backend;
    auto result = backend.log_dir(fs::path("/usr/bin").native(), "test_app");
    REQUIRE(result == nullptr);
}
