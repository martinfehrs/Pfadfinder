/**
 * @file
 * @brief Klasse für Systemumgebungs-Pfadermittlung (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

export module pfadfinder:system_environment;

export import :errors;

namespace fs = std::filesystem;

namespace pfadfinder
{
    /**
     * @brief Klasse für Systemumgebungs-Pfadermittlung.
     *
     * Diese Klasse bietet plattformspezifische Implementierungen zur Pfadermittlung.
     * Die konkreten Methodendefinitionen werden durch plattformspezifische Implementierungsmodule bereitgestellt.
     *
     * Die Methoden liefern den Pfad als std::unique_ptr<char_type[], path_deleter> (dynamisch alloziierte,
     * nullterminierte C-Zeichenkette beliebiger Länge) zurück. Bei Misserfolg wird nullptr zurückgegeben.
     * Der Deleter ist ein Funktionszeiger: delete_path für new[]-Puffer, free_path für malloc-Puffer
     * (z. B. realpath). So kann ein Backend libc-alloziierte Puffer ohne Kopie durchreichen.
     * Die Umwandlung in fs::path erfolgt erst auf höherer Ebene (application_environment).
     */
    export class default_system_environment
    {
    public:
        /**
         * @brief Zeichentyp der Pfad-C-Zeichenketten: char unter Unix, wchar_t unter Windows.
         */
        using char_type = fs::path::value_type;

        /**
         * @brief Deleter für die Pfad-C-Zeichenketten: kapselt einen Funktionszeiger auf die Freigabefunktion.
         *
         * Als eigener Typ (kein nackter Funktionszeiger) ausgeführt, damit std::unique_ptr
         * default-konstruierbar bleibt und nullptr-Rückgaben möglich sind.
         */
        struct path_deleter
        {
            void (*free_fn)(char_type*) = nullptr;

            path_deleter() = default;

            // NOLINTNEXTLINE(google-explicit-constructor)
            path_deleter(void (*f)(char_type*)) : free_fn(f) {}

            void operator()(char_type* p) const
            {
                free_fn(p);
            }
        };

        /**
         * @brief Deleter für mit new[] alloziierte Puffer.
         * @param p Der freizugebende Puffer.
         */
        static void delete_path(char_type* p)
        {
            delete[] p;
        }

        /**
         * @brief Deleter für mit malloc/realloc alloziierte Puffer (z. B. realpath).
         * @param p Der freizugebende Puffer.
         */
        static void free_path(char_type* p)
        {
            std::free(p); // NOLINT(cppcoreguidelines-no-malloc)
        }

        /**
         * @brief Alloziiert einen Puffer für eine C-Zeichenkette mit delete_path-Deleter.
         * @param count Anzahl der Zeichen (inkl. NUL-Terminator).
         * @return std::unique_ptr<char_type[], path_deleter> Der alloziierte Puffer.
         */
        [[nodiscard]] static std::unique_ptr<char_type[], path_deleter> allocate_path(std::size_t count)
        {
            return { new char_type[count], &delete_path };
        }

        default_system_environment() = default;

        /** @brief Virtueller Destruktor für korrekte Ableitung. */
        virtual ~default_system_environment() = default;

        default_system_environment(const default_system_environment&) = default;
        default_system_environment& operator=(const default_system_environment&) = default;
        default_system_environment(default_system_environment&&) = default;
        default_system_environment& operator=(default_system_environment&&) = default;

        /**
         * @brief Gibt den vollständigen Pfad zur ausführbaren Datei zurück.
         * @return std::unique_ptr<char_type[], path_deleter> Der absolute Pfad zur ausführbaren Datei als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> executable_path() const;

        /**
         * @brief Gibt das statische Datenverzeichnis zurück.
         *
         * Unter Linux: /usr/share/\<appname\> (abgeleitet vom Binärverzeichnis).
         * Unter macOS: Resources-Verzeichnis bei gebündelten Anwendungen, sonst share-Verzeichnis.
         * Unter Windows: Gleich dem Binärverzeichnis.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return std::unique_ptr<char_type[], path_deleter> Das statische Datenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> static_data_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const;

        /**
         * @brief Gibt das Benutzer-Datenverzeichnis zurück.
         *
         * Unter Linux: ~/.local/share/\<appname\>.
         * Unter macOS: ~/Library/Application Support/\<appname\> (Bundle) oder ~/.local/share/\<appname\> (CLI).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return std::unique_ptr<char_type[], path_deleter> Das Benutzer-Datenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> data_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const;

        /**
         * @brief Gibt das Benutzer-spezifische Konfigurationsverzeichnis zurück.
         *
         * Unter Linux: ~/.config/\<appname\>.
         * Unter macOS: ~/Library/Preferences/\<appname\> (Bundle) oder ~/.config/\<appname\> (CLI).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return std::unique_ptr<char_type[], path_deleter> Das Benutzer-spezifische Konfigurationsverzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> user_config_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const;

        /**
         * @brief Gibt das Benutzer-spezifische Cache-Verzeichnis zurück.
         *
         * Unter Linux: ~/.cache/\<appname\>.
         * Unter macOS: ~/Library/Caches/\<appname\> (Bundle) oder ~/.cache/\<appname\> (CLI).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Cache.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return std::unique_ptr<char_type[], path_deleter> Das Benutzer-spezifische Cache-Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> cache_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const;

        /**
         * @brief Gibt das Benutzer-spezifische Log-Verzeichnis zurück.
         *
         * Unter Linux: ~/.local/state/\<appname\>/log.
         * Unter macOS: ~/Library/Logs/\<appname\> (Bundle) oder ~/.local/state/\<appname\>/log (CLI).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Logs.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return std::unique_ptr<char_type[], path_deleter> Das Benutzer-spezifische Log-Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> log_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const;

        /**
         * @brief Gibt das temporäre Verzeichnis zurück.
         *
         * Unter Linux: /tmp/\<appname\> oder systemweites Temp-Verzeichnis.
         * Unter macOS: /tmp/\<appname\> oder ~/Library/Caches/TemporaryItems/\<appname\>.
         * Unter Windows: \%TEMP\%/\<appname\>.
         *
         * @param app_name Der Name der Anwendung.
         * @return std::unique_ptr<char_type[], path_deleter> Das temporäre Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> temp_dir(std::string_view app_name) const;

        /**
         * @brief Gibt das Home-Verzeichnis des Benutzers zurück.
         * @return std::unique_ptr<char_type[], path_deleter> Das Home-Verzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> home_dir() const;

        /**
         * @brief Gibt das geteilte Konfigurationsverzeichnis zurück.
         *
         * Unter Linux: /etc/\<appname\>.
         * Unter macOS: /Library/Preferences/\<appname\>.
         * Unter Windows: \%ALLUSERSAPPDATA\%/\<appname\>.
         *
         * @param app_name Der Name der Anwendung.
         * @return std::unique_ptr<char_type[], path_deleter> Das geteilte Konfigurationsverzeichnis als C-Zeichenkette oder nullptr.
         *
         * @note Linux-Backend erlaubt nur Lesen von /etc (kleinster gemeinsamer Nenner).
         */
        [[nodiscard]] virtual std::unique_ptr<char_type[], path_deleter> shared_config_dir(std::string_view app_name) const;
    };
}
