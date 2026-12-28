/**
 * @file test_pfadfinder.cpp
 * @brief Komponententests für die application_environment-Klasse mit Testattrappe
 * @author Martin Fehrs
 */

// Kopfdateien der Standardbibliothek
#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <stdexcept>
#include <fstream>

// Catch2 als einzelne Kopfdatei
#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>

// Einbindung des zu prüfenden Moduls
import pfadfinder;

namespace fs = std::filesystem;

// Testattrappe für Komponententests
// Diese Testattrappe leitet alle Pfade in ein temporäres Verzeichnis um,
// damit wir die Verzeichnisfunktionen ohne Administratorrechte testen können.

namespace test_backend
{
    using char_type = pfadfinder::default_system_environment::char_type;

    [[nodiscard]] pfadfinder::default_system_environment::string_pointer make_test_c_string(std::string_view str)
    {
        std::basic_string<char_type> converted;
        converted.reserve(str.size() + 1);
        for (const char ch : str)
            converted.push_back(static_cast<char_type>(ch));
        converted.push_back(char_type{});

        auto result = pfadfinder::default_system_environment::allocate_path(converted.size());
        if (!result)
            return nullptr;

        std::copy(converted.cbegin(), converted.cend(), result.get());
        return result;
    }

    struct test_system_environment : pfadfinder::default_system_environment
    {
        std::string base_temp_dir;

        test_system_environment() : base_temp_dir((fs::temp_directory_path() / "pfadfinder_test").string())
        {
            // Basisverzeichnis erstellen
            fs::create_directories(base_temp_dir);
        }

        ~test_system_environment() noexcept override
        {
            // Aufräumen
            fs::remove_all(base_temp_dir);
        }

        test_system_environment(const test_system_environment&) = default;
        test_system_environment& operator=(const test_system_environment&) = default;
        test_system_environment(test_system_environment&&) = default;
        test_system_environment& operator=(test_system_environment&&) = default;

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer executable_path() const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/bin/test_app");
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer static_data_dir(std::basic_string_view<char_type> /*exe_dir*/, std::string_view app_name) const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/share/" + std::string{ app_name });
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer data_dir(std::basic_string_view<char_type> /*exe_dir*/, std::string_view app_name) const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/home/.local/share/" + std::string{ app_name });
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer user_config_dir(std::basic_string_view<char_type> /*exe_dir*/, std::string_view app_name) const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/home/.config/" + std::string{ app_name });
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer cache_dir(std::basic_string_view<char_type> /*exe_dir*/, std::string_view app_name) const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/home/.cache/" + std::string{ app_name });
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer log_dir(std::basic_string_view<char_type> /*exe_dir*/, std::string_view app_name) const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/home/.local/state/" + std::string{ app_name } + "/log");
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer temp_dir(std::string_view app_name) const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/tmp/" + std::string{ app_name });
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer home_dir() const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/home");
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer shared_config_dir(std::string_view app_name) const noexcept override
        {
            return make_test_c_string(base_temp_dir + "/var/lib/" + std::string{ app_name });
        }
    };

    // Testattrappe, die für executable_path und home_dir nullptr zurückgibt
    struct failing_test_system_environment : pfadfinder::default_system_environment
    {
        [[nodiscard]] pfadfinder::default_system_environment::string_pointer executable_path() const noexcept override
        {
            return nullptr;
        }

        [[nodiscard]] pfadfinder::default_system_environment::string_pointer home_dir() const noexcept override
        {
            return nullptr;
        }
    };
}

// Komponententests für die application_environment-Klasse mit Testattrappe
TEST_CASE("pfadfinder::application_environment: Unit-Tests mit Mock-Backend")
{
    using test_env_type = pfadfinder::application_environment<test_backend::test_system_environment>;
    const std::string test_app_name = "test_app";
    
    // Erstelle eine Testattrappe und eine Umgebungsinstanz
    test_backend::test_system_environment backend;
    test_env_type env(test_app_name, backend);

    // Test executable_path
    SECTION("executable_path gibt gültigen Pfad zurück")
    {
        auto path = env.executable_path();
        REQUIRE_FALSE(path.empty());
        REQUIRE(path.is_absolute());
        REQUIRE(path == fs::path{ backend.base_temp_dir } / "bin" / "test_app");
    }

    // Test find_executable_path
    SECTION("find_executable_path gibt gültigen Pfad zurück")
    {
        auto result = env.find_executable_path();
        REQUIRE(result.has_value());
        REQUIRE_FALSE(result->empty());
        REQUIRE(result->is_absolute());
        REQUIRE(*result == fs::path{ backend.base_temp_dir } / "bin" / "test_app");
    }

    // Test find_executable_dir
    SECTION("find_executable_dir gibt gültiges Verzeichnis zurück")
    {
        auto result = env.find_executable_dir();
        REQUIRE(result.has_value());
        REQUIRE_FALSE(result->empty());
        REQUIRE(result->is_absolute());
        REQUIRE(*result == fs::path{ backend.base_temp_dir } / "bin");
    }

    // Test executable_dir
    SECTION("executable_dir gibt gültiges Verzeichnis zurück")
    {
        auto dir = env.executable_dir();
        REQUIRE_FALSE(dir.empty());
        REQUIRE(dir.is_absolute());
        REQUIRE(dir == fs::path{ backend.base_temp_dir } / "bin");
    }

    SECTION("executable_dir ist das Elternverzeichnis von executable_path")
    {
        auto exe_path = env.executable_path();
        auto exe_dir = env.executable_dir();
        REQUIRE(exe_dir == exe_path.parent_path());
    }

    // Test home_dir
    SECTION("home_dir gibt gültigen Pfad zurück")
    {
        auto home_dir = env.home_dir();
        REQUIRE_FALSE(home_dir.empty());
        REQUIRE(home_dir.is_absolute());
        REQUIRE(home_dir == fs::path{ backend.base_temp_dir } / "home");
    }

    // Test find_home_dir
    SECTION("find_home_dir gibt gültigen Pfad zurück")
    {
        auto result = env.find_home_dir();
        REQUIRE(result.has_value());
        REQUIRE_FALSE(result->empty());
        REQUIRE(result->is_absolute());
        REQUIRE(*result == fs::path{ backend.base_temp_dir } / "home");
    }

    // Test static_data_dir mit existierendem Verzeichnis
    SECTION("static_data_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        // Verzeichnis erstellen
        auto expected_path = fs::path{ backend.base_temp_dir } / "share" / test_app_name;
        fs::create_directories(expected_path);
        
        auto data_dir = env.static_data_dir();
        REQUIRE(data_dir == expected_path);
        REQUIRE(fs::exists(data_dir));
        REQUIRE(fs::is_directory(data_dir));
    }

    SECTION("static_data_dir mit rel_path gibt gültigen Pfad zurück")
    {
        // Verzeichnis erstellen
        auto expected_path = fs::path{ backend.base_temp_dir } / "share" / test_app_name / "data";
        fs::create_directories(expected_path);
        
        auto data_dir = env.static_data_dir("data");
        REQUIRE(data_dir == expected_path);
        REQUIRE(fs::exists(data_dir));
        REQUIRE(fs::is_directory(data_dir));
    }

    SECTION("static_data_dir wirft wenn Verzeichnis nicht existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "share" / test_app_name;
        // Sicherstellen, dass Verzeichnis nicht existiert
        fs::remove_all(expected_path);
        
        REQUIRE_THROWS_AS(env.static_data_dir(), pfadfinder::directory_not_found);
    }

    // Test find_static_data_dir
    SECTION("find_static_data_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "share" / test_app_name;
        fs::create_directories(expected_path);
        
        auto result = env.find_static_data_dir();
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_static_data_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "share" / test_app_name / "data";
        fs::create_directories(expected_path);
        
        auto result = env.find_static_data_dir("data");
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_static_data_dir gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "share" / test_app_name;
        fs::remove_all(expected_path);
        
        auto result = env.find_static_data_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    // Test data_dir
    SECTION("data_dir wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_data_app", backend);
        REQUIRE_THROWS_AS(env_unique.data_dir(), pfadfinder::directory_not_found);
    }

    SECTION("data_dir mit rel_path wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_data_app", backend);
        REQUIRE_THROWS_AS(env_unique.data_dir("subdir"), pfadfinder::directory_not_found);
    }

    SECTION("data_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name;
        fs::create_directories(expected_path);

        auto dir = env.data_dir();
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    SECTION("data_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name / "subdir";
        fs::create_directories(expected_path);

        auto dir = env.data_dir("subdir");
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    // Test find_data_dir
    SECTION("find_data_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name;
        fs::create_directories(expected_path);
        
        auto result = env.find_data_dir();
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_data_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name / "subdir";
        fs::create_directories(expected_path);
        
        auto result = env.find_data_dir("subdir");
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_data_dir gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        test_env_type env_no_create("nonexistent_find_data_app", backend);
        auto result = env_no_create.find_data_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    // Test create_data_dir
    SECTION("create_data_dir erstellt Verzeichnis und gibt Pfad zurück")
    {
        auto home_dir = env.create_data_dir();
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name;
        REQUIRE(home_dir == expected);
        REQUIRE(fs::exists(home_dir));
        REQUIRE(fs::is_directory(home_dir));
    }

    SECTION("create_data_dir mit rel_path erstellt Verzeichnis")
    {
        auto home_dir = env.create_data_dir("subdir");
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name / "subdir";
        REQUIRE(home_dir == expected);
        REQUIRE(fs::exists(home_dir));
        REQUIRE(fs::is_directory(home_dir));
    }

    // Test user_config_dir
    SECTION("create_user_config_dir erstellt Verzeichnis und gibt Pfad zurück")
    {
        auto config_dir = env.create_user_config_dir();
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".config" / test_app_name;
        REQUIRE(config_dir == expected);
        REQUIRE(fs::exists(config_dir));
        REQUIRE(fs::is_directory(config_dir));
    }

    SECTION("create_user_config_dir mit rel_path erstellt Verzeichnis")
    {
        auto config_dir = env.create_user_config_dir("subdir");
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".config" / test_app_name / "subdir";
        REQUIRE(config_dir == expected);
        REQUIRE(fs::exists(config_dir));
        REQUIRE(fs::is_directory(config_dir));
    }

    SECTION("user_config_dir wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_config_app", backend);
        REQUIRE_THROWS_AS(env_unique.user_config_dir(), pfadfinder::directory_not_found);
    }

    SECTION("user_config_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".config" / test_app_name;
        fs::create_directories(expected_path);

        auto dir = env.user_config_dir();
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    SECTION("user_config_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".config" / test_app_name / "subdir";
        fs::create_directories(expected_path);

        auto dir = env.user_config_dir("subdir");
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    SECTION("user_config_file gibt gültigen Pfad zurück wenn Datei existiert")
    {
        auto config_dir = env.create_user_config_dir();
        auto config_file = config_dir / "test_config.json";
        
        // Datei erstellen
        std::ofstream test_file(config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.user_config_file("test_config.json");
        REQUIRE(result == config_file);
        REQUIRE(fs::exists(result));
        REQUIRE(fs::is_regular_file(result));
    }

    SECTION("user_config_file wirft wenn Datei nicht existiert")
    {
        REQUIRE_THROWS_AS(env.user_config_file("nonexistent_config.json"), pfadfinder::file_not_found);
    }

    SECTION("find_user_config_file gibt gültigen Pfad zurück wenn Datei existiert")
    {
        auto config_dir = env.create_user_config_dir();
        auto config_file = config_dir / "test_config.json";
        
        // Datei erstellen
        std::ofstream test_file(config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.find_user_config_file("test_config.json");
        REQUIRE(result.has_value());
        REQUIRE(result.value() == config_file);
        REQUIRE(fs::exists(result.value()));
        REQUIRE(fs::is_regular_file(result.value()));
    }

    SECTION("find_user_config_file gibt std::nullopt zurück wenn Datei nicht existiert")
    {
        auto result = env.find_user_config_file("nonexistent_config.json");
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("find_user_config_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto config_dir = env.create_user_config_dir();
        auto result = env.find_user_config_dir();
        REQUIRE(result.has_value());
        REQUIRE(result.value() == config_dir);
        REQUIRE(fs::exists(result.value()));
        REQUIRE(fs::is_directory(result.value()));
    }

    SECTION("find_user_config_dir gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        test_env_type env_no_create("nonexistent_config_dir_app", backend);
        auto result = env_no_create.find_user_config_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("find_user_config_dir mit rel_path gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto config_dir = env.create_user_config_dir();
        auto subdir = config_dir / "subdir";
        fs::create_directories(subdir);
        
        auto result = env.find_user_config_dir("subdir");
        REQUIRE(result.has_value());
        REQUIRE(result.value() == subdir);
        REQUIRE(fs::exists(result.value()));
        REQUIRE(fs::is_directory(result.value()));
    }

    SECTION("find_user_config_dir mit rel_path gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        auto result = env.find_user_config_dir("nonexistent_subdir");
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("shared_config_file gibt gültigen Pfad zurück wenn Datei existiert")
    {
        auto config_dir = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        auto config_file = config_dir / "shared_config.json";
        
        // Verzeichnis und Datei erstellen
        fs::create_directories(config_dir);
        std::ofstream test_file(config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.shared_config_file("shared_config.json");
        REQUIRE(result == config_file);
        REQUIRE(fs::exists(result));
        REQUIRE(fs::is_regular_file(result));
    }

    SECTION("shared_config_file wirft wenn Datei nicht existiert")
    {
        REQUIRE_THROWS_AS(env.shared_config_file("nonexistent_shared_config.json"), pfadfinder::file_not_found);
    }

    SECTION("find_shared_config_file gibt gültigen Pfad zurück wenn Datei existiert")
    {
        auto config_dir = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        auto config_file = config_dir / "shared_config.json";
        
        // Verzeichnis und Datei erstellen
        fs::create_directories(config_dir);
        std::ofstream test_file(config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.find_shared_config_file("shared_config.json");
        REQUIRE(result.has_value());
        REQUIRE(result.value() == config_file);
        REQUIRE(fs::exists(result.value()));
        REQUIRE(fs::is_regular_file(result.value()));
    }

    SECTION("find_shared_config_file gibt std::nullopt zurück wenn Datei nicht existiert")
    {
        auto result = env.find_shared_config_file("nonexistent_shared_config.json");
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("find_config_file gibt Benutzer-Konfigurationsdatei zurück wenn diese existiert")
    {
        auto config_dir = env.create_user_config_dir();
        auto config_file = config_dir / "test_config.json";
        
        // Datei im Benutzerkonfigurationsverzeichnis erstellen
        std::ofstream test_file(config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.find_config_file("test_config.json");
        REQUIRE(result.has_value());
        REQUIRE(result.value() == config_file);
    }

    SECTION("find_config_file gibt geteilte Konfigurationsdatei zurück wenn Benutzer-Datei nicht existiert")
    {
        auto user_config_dir = env.create_user_config_dir();
        auto shared_config_dir = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        auto shared_config_file = shared_config_dir / "test_config.json";
        
        // Datei nur im geteilten Konfigurationsverzeichnis erstellen
        fs::create_directories(shared_config_dir);
        std::ofstream test_file(shared_config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.find_config_file("test_config.json");
        REQUIRE(result.has_value());
        REQUIRE(result.value() == shared_config_file);
    }

    SECTION("find_config_file gibt std::nullopt zurück wenn keine Datei existiert")
    {
        auto result = env.find_config_file("nonexistent_config.json");
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("find_config_file gibt Benutzer-Datei zurück wenn beide existieren")
    {
        auto user_config_dir = env.create_user_config_dir();
        auto shared_config_dir = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        
        auto user_config_file = user_config_dir / "test_config.json";
        auto shared_config_file = shared_config_dir / "test_config.json";
        
        // Dateien in beiden Verzeichnissen erstellen
        fs::create_directories(shared_config_dir);
        std::ofstream user_file(user_config_file);
        user_file << "user_config" << std::endl;
        user_file.close();
        std::ofstream shared_file(shared_config_file);
        shared_file << "shared_config" << std::endl;
        shared_file.close();
        
        auto result = env.find_config_file("test_config.json");
        REQUIRE(result.has_value());
        // Sollte die Benutzerkonfigurationsdatei zurückgeben
        REQUIRE(result.value() == user_config_file);
    }

    SECTION("config_files gibt leeren Vektor zurück wenn keine Dateien existieren")
    {
        auto result = env.config_files("nonexistent_config.json");
        REQUIRE(result.empty());
        REQUIRE(result.size() == 0);
    }

    SECTION("config_files gibt Benutzer-Konfigurationsdatei zurück wenn nur diese existiert")
    {
        auto config_dir = env.create_user_config_dir();
        auto config_file = config_dir / "test_config.json";
        
        // Datei im Benutzerkonfigurationsverzeichnis erstellen
        std::ofstream test_file(config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.config_files("test_config.json");
        REQUIRE(result.size() == 1);
        REQUIRE(result.at(0) == config_file);
    }

    SECTION("config_files gibt geteilte Konfigurationsdatei zurück wenn nur diese existiert")
    {
        auto shared_config_dir = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        auto shared_config_file = shared_config_dir / "test_config.json";
        
        // Datei nur im geteilten Konfigurationsverzeichnis erstellen
        fs::create_directories(shared_config_dir);
        std::ofstream test_file(shared_config_file);
        test_file << "{}" << std::endl;
        test_file.close();
        
        auto result = env.config_files("test_config.json");
        REQUIRE(result.size() == 1);
        REQUIRE(result.at(0) == shared_config_file);
    }

    SECTION("config_files gibt beide Konfigurationsdateien zurück wenn beide existieren")
    {
        auto user_config_dir = env.create_user_config_dir();
        auto shared_config_dir = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        
        auto user_config_file = user_config_dir / "test_config.json";
        auto shared_config_file = shared_config_dir / "test_config.json";
        
        // Dateien in beiden Verzeichnissen erstellen
        fs::create_directories(shared_config_dir);
        std::ofstream user_file(user_config_file);
        user_file << "user_config" << std::endl;
        user_file.close();
        std::ofstream shared_file(shared_config_file);
        shared_file << "shared_config" << std::endl;
        shared_file.close();
        
        auto result = env.config_files("test_config.json");
        REQUIRE(result.size() == 2);
        // Benutzerkonfigurationsdatei sollte zuerst sein
        REQUIRE(result.at(0) == user_config_file);
        // Geteilte Konfigurationsdatei sollte zweitens sein
        REQUIRE(result.at(1) == shared_config_file);
    }

    // Test cache_dir
    SECTION("cache_dir wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_cache_app", backend);
        REQUIRE_THROWS_AS(env_unique.cache_dir(), pfadfinder::directory_not_found);
    }

    SECTION("cache_dir mit rel_path wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_cache_app", backend);
        REQUIRE_THROWS_AS(env_unique.cache_dir("subdir"), pfadfinder::directory_not_found);
    }

    SECTION("cache_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".cache" / test_app_name;
        fs::create_directories(expected_path);

        auto dir = env.cache_dir();
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    SECTION("cache_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".cache" / test_app_name / "subdir";
        fs::create_directories(expected_path);

        auto dir = env.cache_dir("subdir");
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    // Test create_cache_dir
    SECTION("create_cache_dir erstellt Verzeichnis und gibt Pfad zurück")
    {
        auto cache_dir = env.create_cache_dir();
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".cache" / test_app_name;
        REQUIRE(cache_dir == expected);
        REQUIRE(fs::exists(cache_dir));
        REQUIRE(fs::is_directory(cache_dir));
    }

    SECTION("create_cache_dir mit rel_path erstellt Verzeichnis")
    {
        auto cache_dir = env.create_cache_dir("subdir");
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".cache" / test_app_name / "subdir";
        REQUIRE(cache_dir == expected);
        REQUIRE(fs::exists(cache_dir));
        REQUIRE(fs::is_directory(cache_dir));
    }

    SECTION("find_cache_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto cache_dir = env.create_cache_dir();
        auto result = env.find_cache_dir();
        REQUIRE(result.has_value());
        REQUIRE(result.value() == cache_dir);
        REQUIRE(fs::exists(result.value()));
        REQUIRE(fs::is_directory(result.value()));
    }

    SECTION("find_cache_dir gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        test_env_type env_no_create("nonexistent_find_cache_app", backend);
        auto result = env_no_create.find_cache_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("find_cache_dir mit rel_path gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto cache_dir = env.create_cache_dir();
        auto subdir = cache_dir / "subdir";
        fs::create_directories(subdir);
        
        auto result = env.find_cache_dir("subdir");
        REQUIRE(result.has_value());
        REQUIRE(result.value() == subdir);
        REQUIRE(fs::exists(result.value()));
        REQUIRE(fs::is_directory(result.value()));
    }

    SECTION("find_cache_dir mit rel_path gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        auto result = env.find_cache_dir("nonexistent_subdir");
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    // Test log_dir
    SECTION("log_dir wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_log_app", backend);
        REQUIRE_THROWS_AS(env_unique.log_dir(), pfadfinder::directory_not_found);
    }

    SECTION("log_dir mit rel_path wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_log_app", backend);
        REQUIRE_THROWS_AS(env_unique.log_dir("subdir"), pfadfinder::directory_not_found);
    }

    SECTION("log_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log";
        fs::create_directories(expected_path);

        auto dir = env.log_dir();
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    SECTION("log_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log" / "subdir";
        fs::create_directories(expected_path);

        auto dir = env.log_dir("subdir");
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    // Test find_log_dir
    SECTION("find_log_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log";
        fs::create_directories(expected_path);
        
        auto result = env.find_log_dir();
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_log_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log" / "subdir";
        fs::create_directories(expected_path);
        
        auto result = env.find_log_dir("subdir");
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_log_dir gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        test_env_type env_no_create("nonexistent_find_log_app", backend);
        auto result = env_no_create.find_log_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    // Test create_log_dir
    SECTION("create_log_dir erstellt Verzeichnis und gibt Pfad zurück")
    {
        auto log_dir = env.create_log_dir();
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log";
        REQUIRE(log_dir == expected);
        REQUIRE(fs::exists(log_dir));
        REQUIRE(fs::is_directory(log_dir));
    }

    SECTION("create_log_dir mit rel_path erstellt Verzeichnis")
    {
        auto log_dir = env.create_log_dir("subdir");
        auto expected = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log" / "subdir";
        REQUIRE(log_dir == expected);
        REQUIRE(fs::exists(log_dir));
        REQUIRE(fs::is_directory(log_dir));
    }

    // Test temp_dir
    SECTION("temp_dir wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_temp_app", backend);
        REQUIRE_THROWS_AS(env_unique.temp_dir(), pfadfinder::directory_not_found);
    }

    SECTION("temp_dir mit rel_path wirft wenn Verzeichnis nicht existiert")
    {
        test_env_type env_unique("nonexistent_temp_app", backend);
        REQUIRE_THROWS_AS(env_unique.temp_dir("subdir"), pfadfinder::directory_not_found);
    }

    SECTION("temp_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name;
        fs::create_directories(expected_path);

        auto dir = env.temp_dir();
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    SECTION("temp_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name / "subdir";
        fs::create_directories(expected_path);

        auto dir = env.temp_dir("subdir");
        REQUIRE(dir == expected_path);
        REQUIRE(fs::exists(dir));
        REQUIRE(fs::is_directory(dir));
    }

    // Test find_temp_dir
    SECTION("find_temp_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name;
        fs::create_directories(expected_path);
        
        auto result = env.find_temp_dir();
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_temp_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name / "subdir";
        fs::create_directories(expected_path);
        
        auto result = env.find_temp_dir("subdir");
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_temp_dir gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        test_env_type env_no_create("nonexistent_find_temp_app", backend);
        auto result = env_no_create.find_temp_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    // Test create_temp_dir
    SECTION("create_temp_dir erstellt Verzeichnis und gibt Pfad zurück")
    {
        auto temp_dir = env.create_temp_dir();
        auto expected = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name;
        REQUIRE(temp_dir == expected);
        REQUIRE(fs::exists(temp_dir));
        REQUIRE(fs::is_directory(temp_dir));
    }

    SECTION("create_temp_dir mit rel_path erstellt Verzeichnis")
    {
        auto temp_dir = env.create_temp_dir("subdir");
        auto expected = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name / "subdir";
        REQUIRE(temp_dir == expected);
        REQUIRE(fs::exists(temp_dir));
        REQUIRE(fs::is_directory(temp_dir));
    }

    // Test shared_config_dir
    SECTION("shared_config_dir wirft immer wenn Verzeichnis nicht existiert")
    {
        test_env_type env_no_create("nonexistent_shared_config", backend);
        REQUIRE_THROWS_AS(env_no_create.shared_config_dir(), pfadfinder::directory_not_found);
    }

    SECTION("shared_config_dir gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        fs::create_directories(expected_path);
        
        auto config_dir = env.shared_config_dir();
        REQUIRE(config_dir == expected_path);
        REQUIRE(fs::exists(config_dir));
        REQUIRE(fs::is_directory(config_dir));
    }

    SECTION("shared_config_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name / "config";
        fs::create_directories(expected_path);
        
        auto config_dir = env.shared_config_dir("config");
        REQUIRE(config_dir == expected_path);
        REQUIRE(fs::exists(config_dir));
        REQUIRE(fs::is_directory(config_dir));
    }

    // Test find_shared_config_dir
    SECTION("find_shared_config_dir gibt gültigen Pfad zurück wenn Verzeichnis existiert")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        fs::create_directories(expected_path);
        
        auto result = env.find_shared_config_dir();
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_shared_config_dir mit rel_path gibt gültigen Pfad zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name / "config";
        fs::create_directories(expected_path);
        
        auto result = env.find_shared_config_dir("config");
        REQUIRE(result.has_value());
        REQUIRE(*result == expected_path);
        REQUIRE(fs::exists(*result));
        REQUIRE(fs::is_directory(*result));
    }

    SECTION("find_shared_config_dir gibt std::nullopt zurück wenn Verzeichnis nicht existiert")
    {
        test_env_type env_no_create("nonexistent_find_shared_config", backend);
        auto result = env_no_create.find_shared_config_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    // Test create_shared_config_dir
    SECTION("create_shared_config_dir erstellt Verzeichnis und gibt Pfad zurück")
    {
        auto config_dir = env.create_shared_config_dir();
        auto expected = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        REQUIRE(config_dir == expected);
        REQUIRE(fs::exists(config_dir));
        REQUIRE(fs::is_directory(config_dir));
    }

    SECTION("create_shared_config_dir mit rel_path erstellt Verzeichnis")
    {
        auto config_dir = env.create_shared_config_dir("subdir");
        auto expected = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name / "subdir";
        REQUIRE(config_dir == expected);
        REQUIRE(fs::exists(config_dir));
        REQUIRE(fs::is_directory(config_dir));
    }

    // Prüfung des Zwischenspeicherverhaltens
    SECTION("executable_path gibt konsistente Werte zurück")
    {
        auto path1 = env.executable_path();
        auto path2 = env.executable_path();
        REQUIRE(path1 == path2);
    }

    SECTION("executable_dir gibt konsistente Werte zurück")
    {
        auto dir1 = env.executable_dir();
        auto dir2 = env.executable_dir();
        REQUIRE(dir1 == dir2);
    }

    SECTION("home_dir gibt konsistente Werte zurück")
    {
        auto dir1 = env.home_dir();
        auto dir2 = env.home_dir();
        REQUIRE(dir1 == dir2);
    }

    SECTION("data_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name;
        fs::create_directories(expected_path);
        auto dir1 = env.data_dir();
        auto dir2 = env.data_dir();
        REQUIRE(dir1 == dir2);
        REQUIRE(dir1 == expected_path);
    }

    SECTION("user_config_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".config" / test_app_name;
        fs::create_directories(expected_path);
        auto dir1 = env.user_config_dir();
        auto dir2 = env.user_config_dir();
        REQUIRE(dir1 == dir2);
        REQUIRE(dir1 == expected_path);
    }

    SECTION("cache_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".cache" / test_app_name;
        fs::create_directories(expected_path);
        auto dir1 = env.cache_dir();
        auto dir2 = env.cache_dir();
        REQUIRE(dir1 == dir2);
        REQUIRE(dir1 == expected_path);
    }

    SECTION("log_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log";
        fs::create_directories(expected_path);
        auto dir1 = env.log_dir();
        auto dir2 = env.log_dir();
        REQUIRE(dir1 == dir2);
        REQUIRE(dir1 == expected_path);
    }

    SECTION("temp_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name;
        fs::create_directories(expected_path);
        auto dir1 = env.temp_dir();
        auto dir2 = env.temp_dir();
        REQUIRE(dir1 == dir2);
        REQUIRE(dir1 == expected_path);
    }

    SECTION("shared_config_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        fs::create_directories(expected_path);
        auto dir1 = env.shared_config_dir();
        auto dir2 = env.shared_config_dir();
        REQUIRE(dir1 == dir2);
    }

    // Prüfungen der Zwischenspeicherung für find_*-Methoden
    SECTION("find_executable_path gibt konsistente Werte zurück")
    {
        auto result1 = env.find_executable_path();
        auto result2 = env.find_executable_path();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_executable_dir gibt konsistente Werte zurück")
    {
        auto result1 = env.find_executable_dir();
        auto result2 = env.find_executable_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_home_dir gibt konsistente Werte zurück")
    {
        auto result1 = env.find_home_dir();
        auto result2 = env.find_home_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_static_data_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "share" / test_app_name;
        fs::create_directories(expected_path);
        auto result1 = env.find_static_data_dir();
        auto result2 = env.find_static_data_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_data_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / test_app_name;
        fs::create_directories(expected_path);
        auto result1 = env.find_data_dir();
        auto result2 = env.find_data_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_user_config_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".config" / test_app_name;
        fs::create_directories(expected_path);
        auto result1 = env.find_user_config_dir();
        auto result2 = env.find_user_config_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_cache_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".cache" / test_app_name;
        fs::create_directories(expected_path);
        auto result1 = env.find_cache_dir();
        auto result2 = env.find_cache_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_log_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "home" / ".local" / "state" / test_app_name / "log";
        fs::create_directories(expected_path);
        auto result1 = env.find_log_dir();
        auto result2 = env.find_log_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_temp_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "tmp" / test_app_name;
        fs::create_directories(expected_path);
        auto result1 = env.find_temp_dir();
        auto result2 = env.find_temp_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    SECTION("find_shared_config_dir gibt konsistente Werte zurück")
    {
        auto expected_path = fs::path{ backend.base_temp_dir } / "var" / "lib" / test_app_name;
        fs::create_directories(expected_path);
        auto result1 = env.find_shared_config_dir();
        auto result2 = env.find_shared_config_dir();
        REQUIRE(result1.has_value());
        REQUIRE(result2.has_value());
        REQUIRE(*result1 == *result2);
    }

    // Test mit verschiedenen app_names
    SECTION("Mehrere Instanzen mit verschiedenen app_names")
    {
        test_env_type env1("app1", backend);
        test_env_type env2("app2", backend);
        
        fs::create_directories(fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / "app1");
        fs::create_directories(fs::path{ backend.base_temp_dir } / "home" / ".local" / "share" / "app2");
        
        auto dir1 = env1.data_dir();
        auto dir2 = env2.data_dir();
        
        // Die Verzeichnisse sollten unterschiedlich sein
        REQUIRE(dir1 != dir2);
        REQUIRE(dir1.filename() == "app1");
        REQUIRE(dir2.filename() == "app2");
    }
}

// Negativtests mit fehlschlagender Plattformschicht (executable_path und home_dir geben std::nullopt zurück)
TEST_CASE("pfadfinder::application_environment: Negativtests mit fehlschlagendem Backend")
{
    using failing_env_type = pfadfinder::application_environment<test_backend::failing_test_system_environment>;

    test_backend::failing_test_system_environment backend;
    failing_env_type env("test_app", backend);

    SECTION("find_executable_path gibt std::nullopt zurück wenn Backend fehlschlägt")
    {
        auto result = env.find_executable_path();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("find_executable_dir gibt std::nullopt zurück wenn Backend fehlschlägt")
    {
        auto result = env.find_executable_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("find_home_dir gibt std::nullopt zurück wenn Backend fehlschlägt")
    {
        auto result = env.find_home_dir();
        REQUIRE_FALSE(result.has_value());
        REQUIRE(result == std::nullopt);
    }

    SECTION("executable_path wirft wenn Backend fehlschlägt")
    {
        REQUIRE_THROWS_AS(env.executable_path(), pfadfinder::indeterminable_exe_path);
    }

    SECTION("executable_dir wirft wenn Backend fehlschlägt")
    {
        REQUIRE_THROWS_AS(env.executable_dir(), pfadfinder::indeterminable_exe_path);
    }

    SECTION("home_dir wirft wenn Backend fehlschlägt")
    {
        REQUIRE_THROWS_AS(env.home_dir(), pfadfinder::environment_variable_not_set);
    }
}

TEST_CASE("pfadfinder::config_list: Verhalten der stapelbasierten Konfigurationsdateiliste")
{
    SECTION("neu erstellte Liste ist leer mit fester Kapazität 2")
    {
        pfadfinder::config_list list;
        REQUIRE(list.empty());
        REQUIRE(list.size() == 0);
        REQUIRE(pfadfinder::config_list::capacity() == 2);
        REQUIRE(list.begin() == list.end());
        REQUIRE_THROWS_AS(list.at(0), std::out_of_range);
    }

    SECTION("config_files befüllt die Liste über den Zugriff der befreundeten Klasse")
    {
        test_backend::test_system_environment backend;
        pfadfinder::application_environment<test_backend::test_system_environment> env("config_list_app", backend);

        auto user_config_dir = env.create_user_config_dir();
        auto shared_config_dir = fs::path{ backend.base_temp_dir } / "var" / "lib" / "config_list_app";
        fs::create_directories(shared_config_dir);
        std::ofstream(user_config_dir / "test_config.json") << "{}" << std::endl;
        std::ofstream(shared_config_dir / "test_config.json") << "{}" << std::endl;

        auto result = env.config_files("test_config.json");
        REQUIRE(result.size() == 2);
        REQUIRE_FALSE(result.empty());
        REQUIRE(result.at(0) == user_config_dir / "test_config.json");
        REQUIRE(result.at(1) == shared_config_dir / "test_config.json");
        REQUIRE(result.at(0) == result[0]); // NOLINT(cppcoreguidelines-pro-bounds-*)
        REQUIRE(result.at(1) == result[1]); // NOLINT(cppcoreguidelines-pro-bounds-*)
        REQUIRE_THROWS_AS(result.at(2), std::out_of_range);

        std::size_t iterated = 0;
        for (const auto& path : result)
        {
            REQUIRE(fs::exists(path));
            ++iterated;
        }
        REQUIRE(iterated == 2);
        REQUIRE(result.end() - result.begin() == 2);
    }

    SECTION("at prüft gegen die Anzahl statt gegen die Kapazität")
    {
        test_backend::test_system_environment backend;
        pfadfinder::application_environment<test_backend::test_system_environment> env("config_list_at_app", backend);

        auto user_config_dir = env.create_user_config_dir();
        std::ofstream(user_config_dir / "test_config.json") << "{}" << std::endl;

        auto result = env.config_files("test_config.json");
        REQUIRE(result.size() == 1);
        REQUIRE(result.at(0) == user_config_dir / "test_config.json");
        REQUIRE_THROWS_AS(result.at(1), std::out_of_range);
    }
}
