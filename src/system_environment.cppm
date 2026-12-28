/**
 * @file
 * @brief Klasse für Systemumgebungs-Pfadermittlung (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <cstddef>
#include <filesystem>
#include <new>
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
     * Die Methoden liefern den Pfad als string_pointer (dynamisch alloziierte,
     * nullterminierte C-Zeichenkette beliebiger Länge) zurück. Bei Misserfolg wird nullptr zurückgegeben.
     * Die Freigabefunktion ist ein Funktionszeiger: delete_path für new[]-Puffer und eine
     * plattformspezifische Freigabefunktion für libc-Puffer (z. B. realpath). So kann eine
     * Plattformschicht libc-alloziierte Puffer ohne Kopie durchreichen.
     * Die Umwandlung in fs::path erfolgt erst auf höherer Ebene (application_environment).
     *
     * @note Alle Methoden sind ausnahmefrei (noexcept). Bei Speichererschöpfung wird nullptr zurückgegeben.
     */
    export class default_system_environment
    {
    public:
        /**
         * @brief Zeichentyp der Pfad-C-Zeichenketten: char unter Unix, wchar_t unter Windows.
         */
        using char_type = fs::path::value_type;

        /**
         * @brief Freigabefunktion für mit new[] alloziierte Puffer.
         * @param p Der freizugebende Puffer.
         */
        static void delete_path(char_type* p) noexcept;

        /**
         * @brief Kapselt einen Funktionszeiger zur Freigabe von Pfad-C-Zeichenketten.
         *
         * Als eigener Typ (kein nackter Funktionszeiger) ausgeführt, damit std::unique_ptr
         * standardkonstruierbar bleibt und nullptr-Rückgaben möglich sind.
         * Die Standard-Freigabefunktion ist delete_path (new[]); für libc-Puffer wird eine passende
         *       Freigabefunktion übergeben.
         */
        struct path_deleter
        {
            void (*free_fn)(char_type*) = &delete_path;

            path_deleter() = default;

            path_deleter(void (*f)(char_type*)) : free_fn(f) {}

            void operator()(char_type* p) const noexcept
            {
                free_fn(p);
            }
        };

        /**
         * @brief Typalias für die zurückgegebenen Pfad-C-Zeichenketten.
         * @note Die Verwendung von unique_ptr für dynamisch dimensionierte
         *       Puffer ist beabsichtigt; std::array ist zur Laufzeit nicht dimensionierbar.
         */
        using string_pointer = std::unique_ptr<char_type[], path_deleter>; // NOLINT(cppcoreguidelines-avoid-c-arrays)

        /**
         * @brief Alloziiert einen Puffer für eine C-Zeichenkette mit delete_path-Freigabefunktion.
         * @param count Anzahl der Zeichen (inkl. NUL-Terminator).
         * @return string_pointer Der alloziierte Puffer.
         */
        [[nodiscard]] static string_pointer allocate_path(std::size_t count) noexcept
        {
            return string_pointer{ new (std::nothrow) char_type[count] };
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
         * @return string_pointer Der absolute Pfad zur ausführbaren Datei als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual string_pointer executable_path() const noexcept;

        /**
         * @brief Gibt das statische Datenverzeichnis zurück.
         *
         * Unter Linux: /usr/share/\<appname\> (abgeleitet vom Binärverzeichnis).
         * Unter macOS: Ressourcenverzeichnis bei gebündelten Anwendungen, sonst Verzeichnis »share«.
         * Unter Windows: Gleich dem Binärverzeichnis.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das statische Datenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual string_pointer static_data_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das Benutzerdatenverzeichnis zurück.
         *
         * Unter Linux: ~/.local/share/\<appname\>.
         * Unter macOS: ~/Library/Application Support/\<appname\> (Anwendungspaket) oder
         *       ~/.local/share/\<appname\> (Kommandozeilenprogramm).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das Benutzerdatenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual string_pointer data_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das benutzerspezifische Konfigurationsverzeichnis zurück.
         *
         * Unter Linux: ~/.config/\<appname\>.
         * Unter macOS: ~/Library/Preferences/\<appname\> (Anwendungspaket) oder
         *       ~/.config/\<appname\> (Kommandozeilenprogramm).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das benutzerspezifische Konfigurationsverzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer user_config_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das benutzerspezifische Zwischenspeicherverzeichnis zurück.
         *
         * Unter Linux: ~/.cache/\<appname\>.
         * Unter macOS: ~/Library/Caches/\<appname\> (Anwendungspaket) oder
         *       ~/.cache/\<appname\> (Kommandozeilenprogramm).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Cache.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das benutzerspezifische Zwischenspeicherverzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer cache_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das benutzerspezifische Protokollverzeichnis zurück.
         *
         * Unter Linux: ~/.local/state/\<appname\>/log.
         * Unter macOS: ~/Library/Logs/\<appname\> (Anwendungspaket) oder
         *       ~/.local/state/\<appname\>/log (Kommandozeilenprogramm).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Logs.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das benutzerspezifische Protokollverzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer log_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das temporäre Verzeichnis zurück.
         *
         * Unter Linux: /tmp/\<appname\> oder systemweites Temporärverzeichnis.
         * Unter macOS: /tmp/\<appname\> oder ~/Library/Caches/TemporaryItems/\<appname\>.
         * Unter Windows: \%TEMP\%/\<appname\>.
         *
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das temporäre Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer temp_dir(std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das Heimverzeichnis des Benutzers zurück.
         * @return string_pointer Das Heimverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual string_pointer home_dir() const noexcept;

        /**
         * @brief Gibt das geteilte Konfigurationsverzeichnis zurück.
         *
         * Unter Linux: /etc/\<appname\>.
         * Unter macOS: /Library/Preferences/\<appname\>.
         * Unter Windows: \%ALLUSERSAPPDATA\%/\<appname\>.
         *
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das geteilte Konfigurationsverzeichnis als C-Zeichenkette oder nullptr.
         *
         * @note Die Linux-Plattformschicht erlaubt nur Lesezugriff auf /etc (kleinster gemeinsamer Nenner).
         */
        [[nodiscard]] virtual string_pointer shared_config_dir(std::string_view app_name) const noexcept;
    };
}
