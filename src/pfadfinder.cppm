/**
 * @file
 * @brief  Plattformübergreifende Bestimmung von Anwendungsverzeichnissen
 * @author Martin Fehrs
 *
 * Dieses Modul bietet die Klasse pfadfinder::application_environment mit Methoden
 * zur Ermittlung plattformspezifischer Verzeichnispfade für Anwendungen
 * (Windows, Linux, macOS).
 */

module;

#include <filesystem>
#include <string>
#include <optional>
#include <utility>

export module pfadfinder;

export import :config_list;
export import :errors;
export import :system_environment;

namespace fs = std::filesystem;

namespace pfadfinder
{

    /**
     * @brief Stellt Methoden zur Bestimmung verschiedener Verzeichnisse einer Anwendung bereit.
     * 
     * Diese Klasse kapselt die Logik zur Ermittlung von Pfaden wie dem Executable-Pfad,
     * Datenverzeichnis, Konfigurationsverzeichnis und Cache-Verzeichnis für verschiedene
     * Plattformen (Windows, Linux, macOS).
     *
     * Die Ergebnisse der Methoden werden als Objektvariablen gecacht, um wiederholte
     * Berechnungen zu vermeiden.
     * 
     * @tparam system_environment Typ der Backend-Implementierung, Standardmäßig pfadfinder::default_system_environment.
     * 
     * @note Wenn kein app_name angegeben wird, wird der Dateiname der ausführbaren Datei verwendet.
     */
    export template <typename system_environment = default_system_environment>
    class application_environment
    {

    public:
  
        /**
         * @brief Erstellt eine neue application_environment Instanz.
         * @param app_name Der Name der Anwendung (optional).
         *                 Wenn nicht angegeben, wird der Dateiname der ausführbaren Datei verwendet.
         * @param system_env Backend-Implementierung für Pfadermittlung.
         */
        explicit application_environment(std::string app_name = "", system_environment system_env = system_environment{}) // NOLINT(performance-unnecessary-value-param)
            : app_name(std::move(app_name)), system_env(std::move_if_noexcept(system_env))
        {}

        /**
         * @brief Gibt den vollständigen Pfad zur ausführbaren Datei zurück.
         * @return fs::path Der vollständige Pfad zur ausführbaren Datei.
         * @throws indeterminable_exe_path Wenn der Pfad zur ausführbaren Datei nicht ermittelt werden kann.
         */
        [[nodiscard]] fs::path executable_path() const
        {
            auto path = get_executable_path();
            if (!path.has_value())
                throw indeterminable_exe_path{};
            return *path;
        }

        /**
         * @brief Gibt den vollständigen Pfad zur ausführbaren Datei zurück oder std::nullopt, falls dieser nicht ermittelt werden kann.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @return std::optional<fs::path> Der vollständige Pfad zur ausführbaren Datei oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_executable_path() const
        {
            return get_executable_path();
        }

        /**
         * @brief Gibt das Verzeichnis der ausführbaren Datei zurück.
         * @return fs::path Das Verzeichnis, das die ausführbare Datei enthält.
         */
        [[nodiscard]] fs::path executable_dir() const
        {
            auto dir = get_executable_dir();
            if (!dir.has_value())
                throw indeterminable_exe_path{};
            return *dir;
        }

        /**
         * @brief Gibt das Verzeichnis der ausführbaren Datei zurück oder std::nullopt, falls dieses nicht ermittelt werden kann.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @return std::optional<fs::path> Das Verzeichnis der ausführbaren Datei oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_executable_dir() const
        {
            return get_executable_dir();
        }

        /**
         * @brief Gibt das statische Datenverzeichnis der Anwendung zurück.
         * 
         * Unter Windows entspricht dies dem Binärverzeichnis.
         * Unter Linux wird das share-Verzeichnis aus dem Binärverzeichnis abgeleitet
         * (z. B. /usr/bin/myapp → /usr/share/myapp).
         * Unter macOS wird bei gebündelten Anwendungen das Resources-Verzeichnis
         * zurückgegeben, ansonsten ähnlich wie Linux das share-Verzeichnis.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das statische Datenverzeichnis der Anwendung (Basis oder Basis + rel_path).
         * @throws directory_not_found Wenn das Verzeichnis nicht existiert.
         */
        [[nodiscard]] fs::path static_data_dir(const fs::path& rel_path = "") const
        {
            auto opt_path = get_static_data_dir();
            if (!opt_path.has_value())
                throw indeterminable_exe_path{};
            auto path = *opt_path;
            if (!rel_path.empty())
                path /= rel_path;
            if (!fs::exists(path) || !fs::is_directory(path))
                throw directory_not_found(path.string());
            return path;
        }

        /**
         * @brief Gibt das statische Datenverzeichnis der Anwendung zurück oder std::nullopt, falls dieses nicht existiert.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return std::optional<fs::path> Das statische Datenverzeichnis der Anwendung (Basis + rel_path) oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_static_data_dir(const fs::path& rel_path = "") const
        {
            auto base = get_static_data_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (fs::exists(path) && fs::is_directory(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Gibt das geteilte Konfigurationsverzeichnis der Anwendung zurück.
         * 
         * Unter Windows entspricht dies \%ALLUSERSAPPDATA\%/\<appname\>.
         * Unter Linux entspricht dies /etc/\<appname\>.
         * Unter macOS entspricht dies /Library/Preferences/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das geteilte Konfigurationsverzeichnis der Anwendung (Basis + rel_path).
         * @throws directory_not_found Wenn das Verzeichnis nicht existiert.
         * 
         * @note Im Gegensatz zu den meisten anderen Methoden hat diese Methode keinen create_dir-Parameter.
         * Verwenden Sie stattdessen create_shared_config_dir(), um das Verzeichnis zu erstellen.
         */
        [[nodiscard]] fs::path shared_config_dir(const fs::path& rel_path = "") const
        {
            auto opt_path = get_shared_config_dir();
            if (!opt_path.has_value())
                throw environment_variable_not_set{ "ALLUSERSAPPDATA" };

            auto path = *opt_path;
            if (!rel_path.empty())
                path /= rel_path;
            if (!fs::exists(path) || !fs::is_directory(path))
                throw directory_not_found(path.string());
            return path;
        }

        /**
         * @brief Gibt das geteilte Konfigurationsverzeichnis der Anwendung zurück oder std::nullopt, falls dieses nicht existiert.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return std::optional<fs::path> Das geteilte Konfigurationsverzeichnis der Anwendung (Basis + rel_path) oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_shared_config_dir(const fs::path& rel_path = "") const
        {
            auto base = get_shared_config_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (fs::exists(path) && fs::is_directory(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Erstellt das geteilte Konfigurationsverzeichnis der Anwendung und gibt es zurück.
         *
         * Unter Windows entspricht dies \%ALLUSERSAPPDATA\%/\<appname\>.
         * Unter Linux entspricht dies /etc/\<appname\>.
         * Unter macOS entspricht dies /Library/Preferences/\<appname\>.
         *
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das geteilte Konfigurationsverzeichnis der Anwendung (Basis + rel_path).
         */
        [[nodiscard]] fs::path create_shared_config_dir(const fs::path& rel_path = "") const
        {
            auto opt_path = get_shared_config_dir();
            if (!opt_path.has_value())
                throw environment_variable_not_set{ "ALLUSERSAPPDATA" };

            auto path = *opt_path;
            if (!rel_path.empty())
                path /= rel_path;
            fs::create_directories(path);
            return path;
        }

        /**
         * @brief Gibt das benutzer-spezifische Datenverzeichnis der Anwendung zurück.
         * 
         * Unter Windows entspricht dies \%APPDATA\%/\<appname\>.
         * Unter Linux entspricht dies ~/.local/share/\<appname\>.
         * Unter macOS entspricht dies bei gebündelten Anwendungen
         * ~/Library/Application Support/\<appname\>, ansonsten ~/.local/share/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-Datenverzeichnis der Anwendung (Basis + rel_path).
         * @throws directory_not_found Wenn das Verzeichnis nicht existiert.
         */
        [[nodiscard]] fs::path data_dir(const fs::path& rel_path = "") const
        {
            auto base = get_data_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (!fs::exists(path) || !fs::is_directory(path))
                throw directory_not_found(path.string());
            return path;
        }

        /**
         * @brief Gibt das Benutzer-spezifische Datenverzeichnis der Anwendung zurück oder std::nullopt, falls dieses nicht existiert.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return std::optional<fs::path> Das Benutzer-Datenverzeichnis der Anwendung (Basis + rel_path) oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_data_dir(const fs::path& rel_path = "") const
        {
            auto base = get_data_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (fs::exists(path) && fs::is_directory(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Erstellt das Benutzer-spezifische Datenverzeichnis und gibt es zurück.
         * 
         * Unter Windows entspricht dies \%APPDATA\%/\<appname\>.
         * Unter Linux entspricht dies ~/.local/share/\<appname\>.
         * Unter macOS entspricht dies bei gebündelten Anwendungen
         * ~/Library/Application Support/\<appname\>, ansonsten ~/.local/share/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-Datenverzeichnis der Anwendung (Basis + rel_path).
         */
        [[nodiscard]] fs::path create_data_dir(const fs::path& rel_path = "") const
        {
            auto base = get_data_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            fs::create_directories(path);
            return path;
        }

        /**
         * @brief Gibt das Benutzer-spezifische Konfigurationsverzeichnis der Anwendung zurück.
         * 
         * Unter Windows entspricht dies \%APPDATA\%/\<appname\>.
         * Unter Linux entspricht dies ~/.config/\<appname\>.
         * Unter macOS entspricht dies bei gebündelten Anwendungen
         * ~/Library/Preferences/\<appname\>, ansonsten ~/.config/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-spezifische Konfigurationsverzeichnis der Anwendung (Basis + rel_path).
         * @throws directory_not_found Wenn das Verzeichnis nicht existiert.
         */
        [[nodiscard]] fs::path user_config_dir(const fs::path& rel_path = "") const
        {
            auto base = get_user_config_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (!fs::exists(path) || !fs::is_directory(path))
                throw directory_not_found(path.string());
            return path;
        }

        /**
         * @brief Erstellt das Benutzer-spezifische Konfigurationsverzeichnis der Anwendung und gibt es zurück.
         * 
         * Unter Windows entspricht dies \%APPDATA\%/\<appname\>.
         * Unter Linux entspricht dies ~/.config/\<appname\>.
         * Unter macOS entspricht dies bei gebündelten Anwendungen
         * ~/Library/Preferences/\<appname\>, ansonsten ~/.config/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-spezifische Konfigurationsverzeichnis der Anwendung (Basis + rel_path).
         */
        [[nodiscard]] fs::path create_user_config_dir(const fs::path& rel_path = "") const
        {
            auto base = get_user_config_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            fs::create_directories(path);
            return path;
        }

        /**
         * @brief Gibt den Pfad zu einer Benutzer-Konfigurationsdatei zurück.
         * 
         * Fügt einen relativen Dateipfad zum Benutzer-Konfigurationsverzeichnis hinzu
         * und prüft, ob die Datei existiert.
         * 
         * @param rel_path Relativer Pfad zur Konfigurationsdatei.
         * @return fs::path Der vollständige Pfad zur Konfigurationsdatei.
         * @throws file_not_found Wenn die Datei nicht existiert.
         */
        [[nodiscard]] fs::path user_config_file(const fs::path& rel_path) const
        {
            auto base = get_user_config_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base / rel_path;
            if (!fs::exists(path) || !fs::is_regular_file(path))
                throw file_not_found(path.string());
            return path;
        }

        /**
         * @brief Gibt den Pfad einer Benutzer-Konfigurationsdatei zurück oder std::nullopt, falls diese nicht existiert.
         * 
         * Fügt einen relativen Dateipfad zum Benutzer-Konfigurationsverzeichnis hinzu
         * und prüft, ob die Datei existiert. Gibt std::nullopt zurück, statt eine Exception zu werfen.
         * 
         * @param rel_path Relativer Pfad zur Konfigurationsdatei.
         * @return std::optional<fs::path> Der vollständige Pfad zur Konfigurationsdatei oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_user_config_file(const fs::path& rel_path) const
        {
            auto base = get_user_config_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base / rel_path;
            if (fs::exists(path) && fs::is_regular_file(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Gibt den Pfad zu einem Benutzer-Konfigurationsverzeichnis zurück oder std::nullopt, falls dieses nicht existiert.
         * 
         * Fügt einen relativen Verzeichnispfad zum Benutzer-Konfigurationsverzeichnis hinzu
         * und prüft, ob das Verzeichnis existiert. Gibt std::nullopt zurück, statt eine Exception zu werfen.
         * 
         * @param rel_path Relativer Pfad zum Konfigurationsverzeichnis.
         * @return std::optional<fs::path> Der vollständige Pfad zum Konfigurationsverzeichnis oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_user_config_dir(const fs::path& rel_path = "") const
        {
            auto base = get_user_config_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (fs::exists(path) && fs::is_directory(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Gibt den Pfad zu einer geteilten Konfigurationsdatei zurück.
         * 
         * Fügt einen relativen Dateipfad zum geteilten Konfigurationsverzeichnis hinzu
         * und prüft, ob die Datei existiert.
         * 
         * @param rel_path Relativer Pfad zur Konfigurationsdatei.
         * @return fs::path Der vollständige Pfad zur Konfigurationsdatei.
         * @throws file_not_found Wenn die Datei nicht existiert.
         */
        [[nodiscard]] fs::path shared_config_file(const fs::path& rel_path) const
        {
            auto opt_dir = get_shared_config_dir();
            if (!opt_dir.has_value())
                throw environment_variable_not_set{ "ALLUSERSAPPDATA" };

            auto path = *opt_dir / rel_path;
            if (!fs::exists(path) || !fs::is_regular_file(path))
                throw file_not_found(path.string());
            return path;
        }

        /**
         * @brief Gibt den Pfad einer geteilten Konfigurationsdatei zurück oder std::nullopt, falls diese nicht existiert.
         * 
         * Fügt einen relativen Dateipfad zum geteilten Konfigurationsverzeichnis hinzu
         * und prüft, ob die Datei existiert. Gibt std::nullopt zurück, statt eine Exception zu werfen.
         * 
         * @param rel_path Relativer Pfad zur Konfigurationsdatei.
         * @return std::optional<fs::path> Der vollständige Pfad zur Konfigurationsdatei oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_shared_config_file(const fs::path& rel_path) const
        {
            auto opt_dir = get_shared_config_dir();
            if (!opt_dir.has_value())
                return std::nullopt;

            auto path = *opt_dir / rel_path;
            if (fs::exists(path) && fs::is_regular_file(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Sucht nach einer Konfigurationsdatei im Benutzer- und dann im geteilten Konfigurationsverzeichnis.
         * 
         * Zuerst wird im Benutzer-Konfigurationsverzeichnis nach der Datei gesucht.
         * Falls diese nicht existiert, wird im geteilten Konfigurationsverzeichnis gesucht.
         * Falls die Datei in keinem der beiden Verzeichnisse existiert, wird std::nullopt zurückgegeben.
         * 
         * @param rel_path Relativer Pfad zur Konfigurationsdatei.
         * @return std::optional<fs::path> Der vollständige Pfad zur gefundenen Konfigurationsdatei oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_config_file(const fs::path& rel_path) const
        {
            auto result = find_user_config_file(rel_path);
            if (result.has_value())
                return result;
            return find_shared_config_file(rel_path);
        }

        /**
         * @brief Gibt alle verfügbaren Konfigurationsdateien zurück.
         *
         * Durchsucht sowohl das Benutzer-Konfigurationsverzeichnis als auch das geteilte
         * Konfigurationsverzeichnis nach der angegebenen Konfigurationsdatei.
         * Gibt alle gefundenen Konfigurationsdateien zurück (0, 1 oder 2 Einträge).
         *
         * @param rel_path Relativer Pfad zur Konfigurationsdatei.
         * @return config_list Die gefundenen Konfigurationsdateien (Benutzer zuerst, dann geteilt).
         *         Die Pfade liegen im Stapel des Objekts, ohne Allokation dynamischen Speichers.
         */
        [[nodiscard]] config_list config_files(const fs::path& rel_path) const
        {
            config_list result;
            auto user_config = find_user_config_file(rel_path);
            if (user_config.has_value())
                result.push_back(*user_config);
            auto shared_config = find_shared_config_file(rel_path);
            if (shared_config.has_value())
                result.push_back(*shared_config);
            return result;
        }

        /**
         * @brief Gibt das Benutzer-spezifische Cache-Verzeichnis der Anwendung zurück.
         * 
         * Unter Windows entspricht dies \%LOCALAPPDATA\%/\<appname\>/Cache.
         * Unter Linux entspricht dies ~/.cache/\<appname\>.
         * Unter macOS entspricht dies bei gebündelten Anwendungen
         * ~/Library/Caches/\<appname\>, ansonsten ~/.cache/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-spezifische Cache-Verzeichnis der Anwendung (Basis + rel_path).
         * @throws directory_not_found Wenn das Verzeichnis nicht existiert.
         */
        [[nodiscard]] fs::path cache_dir(const fs::path& rel_path = "") const
        {
            auto base = get_cache_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (!fs::exists(path) || !fs::is_directory(path))
                throw directory_not_found(path.string());
            return path;
        }

        /**
         * @brief Erstellt das Benutzer-spezifische Cache-Verzeichnis und gibt es zurück.
         * 
         * Unter Windows entspricht dies \%LOCALAPPDATA\%/\<appname\>/Cache.
         * Unter Linux entspricht dies ~/.cache/\<appname\>.
         * Unter macOS entspricht dies bei gebündelten Anwendungen
         * ~/Library/Caches/\<appname\>, ansonsten ~/.cache/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-spezifische Cache-Verzeichnis der Anwendung (Basis + rel_path).
         */
        [[nodiscard]] fs::path create_cache_dir(const fs::path& rel_path = "") const
        {
            auto base = get_cache_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            fs::create_directories(path);
            return path;
        }

        /**
         * @brief Gibt den Pfad zu einem Benutzer-Cache-Verzeichnis zurück oder std::nullopt, falls dieses nicht existiert.
         * 
         * Fügt einen relativen Verzeichnispfad zum Benutzer-Cache-Verzeichnis hinzu
         * und prüft, ob das Verzeichnis existiert. Gibt std::nullopt zurück, statt eine Exception zu werfen.
         * 
         * @param rel_path Relativer Pfad zum Cache-Verzeichnis.
         * @return std::optional<fs::path> Der vollständige Pfad zum Cache-Verzeichnis oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_cache_dir(const fs::path& rel_path = "") const
        {
            auto base = get_cache_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (fs::exists(path) && fs::is_directory(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Gibt das Benutzer-spezifische Log-Verzeichnis der Anwendung zurück.
         * 
         * Unter Windows entspricht dies \%LOCALAPPDATA\%/\<appname\>/Logs.
         * Unter Linux entspricht dies ~/.local/state/\<appname\>/log.
         * Unter macOS (Bundle) entspricht dies ~/Library/Logs/\<appname\>.
         * Unter macOS (CLI) entspricht dies ~/.local/state/\<appname\>/log.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-spezifische Log-Verzeichnis der Anwendung (Basis + rel_path).
         * @throws directory_not_found Wenn das Verzeichnis nicht existiert.
         */
        [[nodiscard]] fs::path log_dir(const fs::path& rel_path = "") const
        {
            auto base = get_log_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (!fs::exists(path) || !fs::is_directory(path))
                throw directory_not_found(path.string());
            return path;
        }

        /**
         * @brief Gibt das Benutzer-spezifische Log-Verzeichnis der Anwendung zurück oder std::nullopt, falls dieses nicht existiert.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return std::optional<fs::path> Das Benutzer-spezifische Log-Verzeichnis der Anwendung (Basis + rel_path) oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_log_dir(const fs::path& rel_path = "") const
        {
            auto base = get_log_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (fs::exists(path) && fs::is_directory(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Erstellt das Benutzer-spezifische Log-Verzeichnis und gibt es zurück.
         * 
         * Unter Windows entspricht dies \%LOCALAPPDATA\%/\<appname\>/Logs.
         * Unter Linux entspricht dies ~/.local/state/\<appname\>/log.
         * Unter macOS (Bundle) entspricht dies ~/Library/Logs/\<appname\>.
         * Unter macOS (CLI) entspricht dies ~/.local/state/\<appname\>/log.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das Benutzer-spezifische Log-Verzeichnis der Anwendung (Basis + rel_path).
         */
        [[nodiscard]] fs::path create_log_dir(const fs::path& rel_path = "") const
        {
            auto base = get_log_dir();
            if (!base.has_value())
                throw environment_variable_not_set{ "HOME" };
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            fs::create_directories(path);
            return path;
        }

        /**
         * @brief Gibt das temporäre Verzeichnis der Anwendung zurück.
         * 
         * Unter Windows entspricht dies \%TEMP\%/\<appname\>.
         * Unter Linux entspricht dies /tmp/\<appname\> oder dem systemweiten Temp-Verzeichnis.
         * Unter macOS entspricht dies /tmp/\<appname\> oder ~/Library/Caches/TemporaryItems/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das temporäre Verzeichnis der Anwendung (Basis + rel_path).
         * @throws directory_not_found Wenn das Verzeichnis nicht existiert.
         */
        [[nodiscard]] fs::path temp_dir(const fs::path& rel_path = "") const
        {
            auto opt_path = get_temp_dir();
            if (!opt_path.has_value())
                throw environment_variable_not_set{ "TEMP" };

            auto path = *opt_path;
            if (!rel_path.empty())
                path /= rel_path;
            if (!fs::exists(path) || !fs::is_directory(path))
                throw directory_not_found(path.string());
            return path;
        }

        /**
         * @brief Gibt das temporäre Verzeichnis der Anwendung zurück oder std::nullopt, falls dieses nicht existiert.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return std::optional<fs::path> Das temporäre Verzeichnis der Anwendung (Basis + rel_path) oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_temp_dir(const fs::path& rel_path = "") const
        {
            auto base = get_temp_dir();
            if (!base.has_value())
                return std::nullopt;
            auto path = *base;
            if (!rel_path.empty())
                path /= rel_path;
            if (fs::exists(path) && fs::is_directory(path))
                return path;
            return std::nullopt;
        }

        /**
         * @brief Erstellt das temporäre Verzeichnis der Anwendung und gibt es zurück.
         * 
         * Unter Windows entspricht dies \%TEMP\%/\<appname\>.
         * Unter Linux entspricht dies /tmp/\<appname\> oder dem systemweiten Temp-Verzeichnis.
         * Unter macOS entspricht dies /tmp/\<appname\> oder ~/Library/Caches/TemporaryItems/\<appname\>.
         * 
         * @param rel_path Relativer Pfad zum Basisverzeichnis (optional).
         * @return fs::path Das temporäre Verzeichnis der Anwendung (Basis + rel_path).
         */
        [[nodiscard]] fs::path create_temp_dir(const fs::path& rel_path = "") const
        {
            auto opt_path = get_temp_dir();
            if (!opt_path.has_value())
                throw environment_variable_not_set{ "TEMP" };

            auto path = *opt_path;
            if (!rel_path.empty())
                path /= rel_path;
            fs::create_directories(path);
            return path;
        }

        /**
         * @brief Gibt das Home-Verzeichnis des Benutzers zurück.
         * 
         * Unter Windows entspricht dies \%USERPROFILE\%.
         * Unter Linux und macOS entspricht dies $HOME.
         * 
         * @return fs::path Das Home-Verzeichnis des Benutzers.
         */
        [[nodiscard]] fs::path home_dir() const
        {
            auto path = get_home_dir();
            if (!path.has_value())
                throw environment_variable_not_set{ "HOME" };
            return *path;
        }

        /**
         * @brief Gibt das Home-Verzeichnis des Benutzers zurück oder std::nullopt, falls dieses nicht ermittelt werden kann.
         *
         * Gibt std::nullopt zurück, statt eine Exception zu werfen.
         *
         * @return std::optional<fs::path> Das Home-Verzeichnis des Benutzers oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> find_home_dir() const
        {
            return get_home_dir();
        }

    private:

        /**
         * @brief Wandelt die C-Zeichenkette des Backends in einen fs::path um.
         *
         * Der Zeichentyp ist fs::path::value_type (char unter Unix, wchar_t unter
         * Windows), sodass die Umwandlung ohne Neukodierung erfolgt.
         */
        [[nodiscard]] static fs::path to_fs_path(const fs::path::value_type* str)
        {
            return fs::path{ str };
        }

        /**
         * @brief Gibt den gecachten Pfad zur ausführbaren Datei zurück.
         * @return std::optional<fs::path> Der gecachte Pfad zur ausführbaren Datei oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> get_executable_path() const
        {
            if (!cached_executable_path.has_value())
            {
                auto str = system_env.executable_path();
                if (str)
                {
                    fs::path path = to_fs_path(str.get());

                    // Setze app_name auf den Dateinamen ohne Dateierweiterung, falls noch nicht gesetzt
                    if (app_name.empty())
                    {
#ifdef _WIN32
                        const auto stem_u8 = path.stem().u8string();
                        app_name.assign(reinterpret_cast<const char*>(stem_u8.data()), stem_u8.size());
#else
                        app_name = path.stem().string();
#endif
                    }

                    cached_executable_path = std::move(path);
                }
                return cached_executable_path;
            }
            return cached_executable_path;
        }

        /**
         * @brief Gibt das gecachte Verzeichnis der ausführbaren Datei zurück.
         * @return std::optional<fs::path> Das gecachte Verzeichnis der ausführbaren Datei oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> get_executable_dir() const
        {
            if (!cached_executable_dir.has_value())
            {
                auto exe_path = get_executable_path();
                if (exe_path.has_value())
                    cached_executable_dir = exe_path->parent_path();
                return cached_executable_dir;
            }
            return cached_executable_dir;
        }

        /**
         * @brief Gibt das gecachte statische Datenverzeichnis zurück.
         * @return std::optional<fs::path> Das gecachte statische Datenverzeichnis oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> get_static_data_dir() const
        {
            if (!cached_static_data_dir.has_value())
            {
                auto exe_dir = get_executable_dir();
                if (!exe_dir.has_value())
                    return std::nullopt;
                auto str = system_env.static_data_dir(exe_dir->c_str(), app_name.c_str());
                if (str)
                    cached_static_data_dir = to_fs_path(str.get());
            }
            return cached_static_data_dir;
        }

        /**
         * @brief Gibt das gecachte Benutzer-Datenverzeichnis zurück.
         * @return fs::path Das gecachte Benutzer-Datenverzeichnis.
         */
        [[nodiscard]] std::optional<fs::path> get_data_dir() const
        {
            if (!cached_data_dir.has_value())
            {
                auto exe_dir = get_executable_dir();
                if (!exe_dir.has_value())
                    return std::nullopt;
                auto str = system_env.data_dir(exe_dir->c_str(), app_name.c_str());
                if (str)
                    cached_data_dir = to_fs_path(str.get());
                return cached_data_dir;
            }
            return cached_data_dir;
        }

        /**
         * @brief Gibt das gecachte Benutzer-spezifische Konfigurationsverzeichnis zurück.
         * @return fs::path Das gecachte Benutzer-spezifische Konfigurationsverzeichnis.
         */
        [[nodiscard]] std::optional<fs::path> get_user_config_dir() const
        {
            if (!cached_user_config_dir.has_value())
            {
                auto exe_dir = get_executable_dir();
                if (!exe_dir.has_value())
                    return std::nullopt;
                auto str = system_env.user_config_dir(exe_dir->c_str(), app_name.c_str());
                if (str)
                    cached_user_config_dir = to_fs_path(str.get());
                return cached_user_config_dir;
            }
            return cached_user_config_dir;
        }

        /**
         * @brief Gibt das gecachte Benutzer-spezifische Cache-Verzeichnis zurück.
         * @return fs::path Das gecachte Benutzer-spezifische Cache-Verzeichnis.
         */
        [[nodiscard]] std::optional<fs::path> get_cache_dir() const
        {
            if (!cached_cache_dir.has_value())
            {
                auto exe_dir = get_executable_dir();
                if (!exe_dir.has_value())
                    return std::nullopt;
                auto str = system_env.cache_dir(exe_dir->c_str(), app_name.c_str());
                if (str)
                    cached_cache_dir = to_fs_path(str.get());
                return cached_cache_dir;
            }
            return cached_cache_dir;
        }

        /**
         * @brief Gibt das gecachte Benutzer-spezifische Log-Verzeichnis zurück.
         * @return fs::path Das gecachte Benutzer-spezifische Log-Verzeichnis.
         */
        [[nodiscard]] std::optional<fs::path> get_log_dir() const
        {
            if (!cached_log_dir.has_value())
            {
                auto exe_dir = get_executable_dir();
                if (!exe_dir.has_value())
                    return std::nullopt;
                auto str = system_env.log_dir(exe_dir->c_str(), app_name.c_str());
                if (str)
                    cached_log_dir = to_fs_path(str.get());
                return cached_log_dir;
            }
            return cached_log_dir;
        }

        /**
         * @brief Gibt das gecachte temporäre Verzeichnis zurück.
         * @return fs::path Das gecachte temporäre Verzeichnis.
         */
        [[nodiscard]] std::optional<fs::path> get_temp_dir() const
        {
            if (!cached_temp_dir.has_value())
            {
                auto str = system_env.temp_dir(app_name.c_str());
                if (str)
                    cached_temp_dir = to_fs_path(str.get());
                return cached_temp_dir;
            }
            return cached_temp_dir;
        }

        /**
         * @brief Gibt das gecachte geteilte Konfigurationsverzeichnis zurück.
         * @return fs::path Das gecachte geteilte Konfigurationsverzeichnis.
         */
        [[nodiscard]] std::optional<fs::path> get_shared_config_dir() const
        {
            if (!cached_shared_config_dir.has_value())
            {
                auto str = system_env.shared_config_dir(app_name.c_str());
                if (str)
                    cached_shared_config_dir = to_fs_path(str.get());
                return cached_shared_config_dir;
            }
            return cached_shared_config_dir;
        }

        /**
         * @brief Gibt das gecachte Home-Verzeichnis des Benutzers zurück.
         * @return std::optional<fs::path> Das gecachte Home-Verzeichnis oder std::nullopt.
         */
        [[nodiscard]] std::optional<fs::path> get_home_dir() const
        {
            if (!cached_home_dir.has_value())
            {
                auto str = system_env.home_dir();
                if (str)
                    cached_home_dir = to_fs_path(str.get());
                return cached_home_dir;
            }
            return cached_home_dir;
        }

        /** @brief Der Name der Anwendung. */
        mutable std::string app_name;

        /** @brief Plattformspezifische Implementierung für Pfadermittlung. */
        [[no_unique_address]] system_environment system_env;

        // Cache für die berechneten Pfade (Lazy Initialization)
        /** @brief Gecachter Pfad zur ausführbaren Datei. */
        mutable std::optional<fs::path> cached_executable_path;
        /** @brief Gecachtes Verzeichnis der ausführbaren Datei. */
        mutable std::optional<fs::path> cached_executable_dir;
        /** @brief Gecachtes statisches Datenverzeichnis. */
        mutable std::optional<fs::path> cached_static_data_dir;
        /** @brief Gecachtes Benutzer-Datenverzeichnis. */
        mutable std::optional<fs::path> cached_data_dir;
        /** @brief Gecachtes Benutzer-spezifische Konfigurationsverzeichnis. */
        mutable std::optional<fs::path> cached_user_config_dir;
        /** @brief Gecachtes Benutzer-spezifische Cache-Verzeichnis. */
        mutable std::optional<fs::path> cached_cache_dir;
        /** @brief Gecachtes Benutzer-spezifische Log-Verzeichnis. */
        mutable std::optional<fs::path> cached_log_dir;
        /** @brief Gecachtes temporäres Verzeichnis. */
        mutable std::optional<fs::path> cached_temp_dir;
        /** @brief Gecachtes Home-Verzeichnis. */
        mutable std::optional<fs::path> cached_home_dir;
        /** @brief Gecachtes geteiltes Konfigurationsverzeichnis. */
        mutable std::optional<fs::path> cached_shared_config_dir;
    };

}
