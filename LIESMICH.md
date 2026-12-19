# Pfadfinder

Projekt zur plattformübergreifenden Bestimmung gebräuchlicher Anwendungsverzeichnisse.

## Beschreibung

Mittels einer Instanz der Klasse `pfadfinder::application_environment` erhält man
Zugriff auf folgende Betriebssystemabhängigen Pfade und deren Unterpfade.

### Windows

| Methode | Pfad |
|---------|------|
| `executable_path()` | Vollständiger Pfad zur ausführbaren Datei |
| `find_executable_path()` | Wie `executable_path()`, gibt `std::optional` zurück |
| `executable_dir()` | Verzeichnis, das die ausführbare Datei enthält |
| `find_executable_dir()` | Wie `executable_dir()`, gibt `std::optional` zurück |
| `static_data_dir()` | Binärverzeichnis |
| `find_static_data_dir()` | Wie `static_data_dir()`, gibt `std::optional` zurück |
| `shared_config_dir()` | `%ALLUSERSAPPDATA%\<appname>` |
| `find_shared_config_dir()` | Wie `shared_config_dir()`, gibt `std::optional` zurück |
| `create_shared_config_dir()` | Erstellt `%ALLUSERSAPPDATA%\<appname>` |
| `data_dir()` | `%APPDATA%\<appname>` |
| `find_data_dir()` | Wie `data_dir()`, gibt `std::optional` zurück |
| `create_data_dir()` | Erstellt `%APPDATA%\<appname>` |
| `user_config_dir()` | `%APPDATA%\<appname>` |
| `find_user_config_dir()` | Wie `user_config_dir()`, gibt `std::optional` zurück |
| `create_user_config_dir()` | Erstellt `%APPDATA%\<appname>` |
| `user_config_file()` | `%APPDATA%\<appname>\<datei>` (mit Dateiexistenzprüfung) |
| `find_user_config_file()` | Wie `user_config_file()`, gibt `std::optional` zurück |
| `shared_config_file()` | `%ALLUSERSAPPDATA%\<appname>\<datei>` (mit Dateiexistenzprüfung) |
| `find_shared_config_file()` | Wie `shared_config_file()`, gibt `std::optional` zurück |
| `find_config_file()` | Sucht Benutzer- dann geteilte Konfigurationsdatei (gibt `std::optional` zurück) |
| `config_files()` | Gibt alle verfügbaren Konfigurationsdateien zurück (0, 1 oder 2) |
| `cache_dir()` | `%LOCALAPPDATA%\<appname>\Cache` |
| `find_cache_dir()` | Wie `cache_dir()`, gibt `std::optional` zurück |
| `create_cache_dir()` | Erstellt `%LOCALAPPDATA%\<appname>\Cache` |
| `log_dir()` | `%LOCALAPPDATA%\<appname>\Logs` |
| `find_log_dir()` | Wie `log_dir()`, gibt `std::optional` zurück |
| `create_log_dir()` | Erstellt `%LOCALAPPDATA%\<appname>\Logs` |
| `temp_dir()` | `%TEMP%\<appname>` |
| `find_temp_dir()` | Wie `temp_dir()`, gibt `std::optional` zurück |
| `create_temp_dir()` | Erstellt `%TEMP%\<appname>` |
| `home_dir()` | `%USERPROFILE%` |
| `find_home_dir()` | Wie `home_dir()`, gibt `std::optional` zurück |

### macOS

| Methode | Bundle | CLI |
|---------|--------|-----|
| `executable_path()` | Vollständiger Pfad zur ausführbaren Datei | Vollständiger Pfad zur ausführbaren Datei |
| `find_executable_path()` | Wie `executable_path()`, gibt `std::optional` zurück | Wie `executable_path()`, gibt `std::optional` zurück |
| `executable_dir()` | Verzeichnis, das die ausführbare Datei enthält | Verzeichnis, das die ausführbare Datei enthält |
| `find_executable_dir()` | Wie `executable_dir()`, gibt `std::optional` zurück | Wie `executable_dir()`, gibt `std::optional` zurück |
| `static_data_dir()` | `Resources`-Verzeichnis | Abgeleitet vom Binärpfad |
| `find_static_data_dir()` | Wie `static_data_dir()`, gibt `std::optional` zurück | Wie `static_data_dir()`, gibt `std::optional` zurück |
| `shared_config_dir()` | `/Library/Preferences/<appname>` | `/Library/Preferences/<appname>` |
| `find_shared_config_dir()` | Wie `shared_config_dir()`, gibt `std::optional` zurück | Wie `shared_config_dir()`, gibt `std::optional` zurück |
| `create_shared_config_dir()` | Erstellt `/Library/Preferences/<appname>` | Erstellt `/Library/Preferences/<appname>` |
| `data_dir()` | `~/Library/Application Support/<appname>` | `~/.local/share/<appname>` |
| `find_data_dir()` | Wie `data_dir()`, gibt `std::optional` zurück | Wie `data_dir()`, gibt `std::optional` zurück |
| `create_data_dir()` | Erstellt `~/Library/Application Support/<appname>` | Erstellt `~/.local/share/<appname>` |
| `user_config_dir()` | `~/Library/Preferences/<appname>` | `~/.config/<appname>` |
| `find_user_config_dir()` | Wie `user_config_dir()`, gibt `std::optional` zurück | Wie `user_config_dir()`, gibt `std::optional` zurück |
| `create_user_config_dir()` | Erstellt `~/Library/Preferences/<appname>` | Erstellt `~/.config/<appname>` |
| `user_config_file()` | `~/Library/Preferences/<appname>/<datei>` (mit Dateiexistenzprüfung) | `~/.config/<appname>/<datei>` (mit Dateiexistenzprüfung) |
| `find_user_config_file()` | Wie `user_config_file()`, gibt `std::optional` zurück | Wie `user_config_file()`, gibt `std::optional` zurück |
| `shared_config_file()` | `/Library/Preferences/<appname>/<datei>` (mit Dateiexistenzprüfung) | `/Library/Preferences/<appname>/<datei>` (mit Dateiexistenzprüfung) |
| `find_shared_config_file()` | Wie `shared_config_file()`, gibt `std::optional` zurück | Wie `shared_config_file()`, gibt `std::optional` zurück |
| `find_config_file()` | Sucht Benutzer- dann geteilte Konfigurationsdatei (gibt `std::optional` zurück) | Sucht Benutzer- dann geteilte Konfigurationsdatei (gibt `std::optional` zurück) |
| `config_files()` | Gibt alle verfügbaren Konfigurationsdateien zurück (0, 1 oder 2) | Gibt alle verfügbaren Konfigurationsdateien zurück (0, 1 oder 2) |
| `cache_dir()` | `~/Library/Caches/<appname>` | `~/.cache/<appname>` |
| `find_cache_dir()` | Wie `cache_dir()`, gibt `std::optional` zurück | Wie `cache_dir()`, gibt `std::optional` zurück |
| `create_cache_dir()` | Erstellt `~/Library/Caches/<appname>` | Erstellt `~/.cache/<appname>` |
| `log_dir()` | `~/Library/Logs/<appname>` | `~/.local/state/<appname>/log` |
| `find_log_dir()` | Wie `log_dir()`, gibt `std::optional` zurück | Wie `log_dir()`, gibt `std::optional` zurück |
| `create_log_dir()` | Erstellt `~/Library/Logs/<appname>` | Erstellt `~/.local/state/<appname>/log` |
| `temp_dir()` | `~/Library/Caches/TemporaryItems/<appname>` | `/tmp/<appname>` |
| `find_temp_dir()` | Wie `temp_dir()`, gibt `std::optional` zurück | Wie `temp_dir()`, gibt `std::optional` zurück |
| `create_temp_dir()` | Erstellt `~/Library/Caches/TemporaryItems/<appname>` | Erstellt `/tmp/<appname>` |
| `home_dir()` | `$HOME` | `$HOME` |
| `find_home_dir()` | Wie `home_dir()`, gibt `std::optional` zurück | Wie `home_dir()`, gibt `std::optional` zurück |

### Linux

| Methode | Pfad |
|---------|------|
| `executable_path()` | Vollständiger Pfad zur ausführbaren Datei |
| `find_executable_path()` | Wie `executable_path()`, gibt `std::optional` zurück |
| `executable_dir()` | Verzeichnis, das die ausführbare Datei enthält |
| `find_executable_dir()` | Wie `executable_dir()`, gibt `std::optional` zurück |
| `static_data_dir()` | Abgeleitet vom Binärpfad (z. B. `/usr/bin/myapp` → `/usr/share/myapp`) |
| `find_static_data_dir()` | Wie `static_data_dir()`, gibt `std::optional` zurück |
| `shared_config_dir()` | `/etc/<appname>` |
| `find_shared_config_dir()` | Wie `shared_config_dir()`, gibt `std::optional` zurück |
| `create_shared_config_dir()` | Erstellt `/etc/<appname>` |
| `data_dir()` | `~/.local/share/<appname>` |
| `find_data_dir()` | Wie `data_dir()`, gibt `std::optional` zurück |
| `create_data_dir()` | Erstellt `~/.local/share/<appname>` |
| `user_config_dir()` | `~/.config/<appname>` |
| `find_user_config_dir()` | Wie `user_config_dir()`, gibt `std::optional` zurück |
| `create_user_config_dir()` | Erstellt `~/.config/<appname>` |
| `user_config_file()` | `~/.config/<appname>/<datei>` (mit Dateiexistenzprüfung) |
| `find_user_config_file()` | Wie `user_config_file()`, gibt `std::optional` zurück |
| `shared_config_file()` | `/etc/<appname>/<datei>` (mit Dateiexistenzprüfung) |
| `find_shared_config_file()` | Wie `shared_config_file()`, gibt `std::optional` zurück |
| `find_config_file()` | Sucht Benutzer- dann geteilte Konfigurationsdatei (gibt `std::optional` zurück) |
| `config_files()` | Gibt alle verfügbaren Konfigurationsdateien zurück (0, 1 oder 2) |
| `cache_dir()` | `~/.cache/<appname>` |
| `find_cache_dir()` | Wie `cache_dir()`, gibt `std::optional` zurück |
| `create_cache_dir()` | Erstellt `~/.cache/<appname>` |
| `log_dir()` | `~/.local/state/<appname>/log` |
| `find_log_dir()` | Wie `log_dir()`, gibt `std::optional` zurück |
| `create_log_dir()` | Erstellt `~/.local/state/<appname>/log` |
| `temp_dir()` | `/tmp/<appname>` oder systemweites Temp-Verzeichnis |
| `find_temp_dir()` | Wie `temp_dir()`, gibt `std::optional` zurück |
| `create_temp_dir()` | Erstellt `/tmp/<appname>` oder systemweites Temp-Verzeichnis |
| `home_dir()` | `$HOME` |
| `find_home_dir()` | Wie `home_dir()`, gibt `std::optional` zurück |

## Verschiedensprachige Dokumentation

- [🇩🇪 Deutsche Dokumentation](https://martinfehrs.github.io/Pfadfinder/de/)
- [🇬🇧 English Documentation](https://martinfehrs.github.io/Pfadfinder/en/)

## Voraussetzungen

- C++20
- CMake 3.28 oder höher
- Ninja (im PATH)
- Compiler mit C++-Modul-Unterstützung (GCC 15, Clang 19, MSVC 19.40+)

## Erstellung

Die Abhängigkeiten installiert `cmake/conan_provider.cmake` automatisch beim ersten `find_package()` — ein explizites `conan install` (und `conan profile detect`) ist nicht nötig.

### Unter macOS mit LLVM Clang:

**Hinweis:** Apple Clang unterstützt aktuell keine ausreichende C++-Modulunterstützung. Daher wird LLVM Clang verwendet.

```bash
brew install llvm
export PATH="$(brew --prefix llvm)/bin:$PATH"
cmake --preset=conan-release
cmake --build --preset=conan-release
```

Das Preset setzt über `cmake/darwin_llvm.cmake` automatisch `clang`/`clang++` aus dem PATH (also LLVM 22) als Compiler.

### Unter Linux:

```bash
cmake --preset=conan-release
cmake --build --preset=conan-release
```

### Unter Windows:

CMake findet `cl` automatisch, wenn es aus einer Developer-Eingabeaufforderung gestartet wird.

```bash
cmake --preset=conan-release
cmake --build --preset=conan-release
```

### Debug-Build:

```bash
cmake --preset=conan-debug
cmake --build --preset=conan-debug
```

## Verwendungsbeispiele

### Ohne Anpassungen

```cpp
import std;
import pfadfinder;

int main() try
{
    pfadfinder::application_environment env{};

    std::println("Executable:    {}", env.executable_path().string());
    std::println("Home Dir:      {}", env.home_dir().string());
    std::println("Data Dir:      {}", env.data_dir().string());
    std::println("Config Dir:    {}", env.user_config_dir().string());
    std::println("Cache Dir:     {}", env.cache_dir().string());
 
    return 0;
}
catch(const pfadfinder::error& e)
{
    std::println(stderr, "Fehler: {}", e.what());
    return 1;    
}
```

### Mit benutzerdefiniertem Anwendungsnamen

```cpp
import std;
import pfadfinder;

int main() try
{
    pfadfinder::application_environment env{ "my_app" };

    std::println("Executable:    {}", env.executable_path().string());
    std::println("Home Dir:      {}", env.home_dir().string());
    std::println("Data Dir:      {}", env.data_dir().string());
    std::println("Config Dir:    {}", env.user_config_dir().string());
    std::println("Cache Dir:     {}", env.cache_dir().string());
 
    return 0;
}
catch(const pfadfinder::error& e)
{
    std::println(stderr, "Fehler: {}", e.what());
    return 1;    
}
```

### Mit angepasster Systemumgebung

```cpp
import std;
import pfadfinder;

namespace fs = std::filesystem;

struct my_custom_environment : pfadfinder::default_system_environment
{
    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> make_path(const std::string& suffix) const
    {
        auto home = default_system_environment::home_dir();
        if (!home)
            return nullptr;
        const fs::path result = fs::path{ home.get() } / suffix;
        const auto native = result.native();
        auto buffer = std::make_unique<fs::path::value_type[]>(native.size() + 1);
        std::copy(native.begin(), native.end(), buffer.get());
        buffer[native.size()] = fs::path::value_type{};
        return buffer;
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> user_config_dir(std::basic_string_view<fs::path::value_type>, std::string_view app_name) const override
    {
        return make_path(std::format(".{}", app_name));
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> data_dir(std::basic_string_view<fs::path::value_type>, std::string_view app_name) const override
    {
        return make_path(std::format(".{}", app_name));
    }

    [[nodiscard]] std::unique_ptr<fs::path::value_type[]> cache_dir(std::basic_string_view<fs::path::value_type>, std::string_view app_name) const override
    {
        return make_path(std::format(".{}", app_name));
    }
};

int main() try
{
    pfadfinder::application_environment env{ my_custom_environment{} };

    // Ermittle verschiedene Verzeichnisse
    std::println("Executable:    {}", env.executable_path().string());
    std::println("Home Dir:      {}", env.home_dir().string());
    std::println("Data Dir:      {}", env.data_dir().string());
    std::println("Config Dir:    {}", env.user_config_dir().string());
    std::println("Cache Dir:     {}", env.cache_dir().string());
 
    return 0;
}
catch(const pfadfinder::error& e)
{
    std::println(stderr, "Fehler: {}", e.what());
    return 1;    
}
```

## Testausführung 

```bash
cmake --build --preset=conan-release --target test
```

## Autor

Martin Fehrs
