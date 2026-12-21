/**
 * @file
 * @brief Klasse für Systemumgebungs-Pfadermittlung (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <cstdlib>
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
     * Der Deleter ist ein Funktionszeiger: delete_path für new[]-Puffer, free_path für malloc-Puffer
     * (z. B. realpath). So kann ein Backend libc-alloziierte Puffer ohne Kopie durchreichen.
     * Die Umwandlung in fs::path erfolgt erst auf höherer Ebene (application_environment).
     *
     * @note Alle Methoden sind ausnahmefrei (noexcept). Allokationen erfolgen ausschließlich
     *       über new(std::nothrow); bei Speichererschöpfung wird nullptr zurückgegeben.
     */
    export class default_system_environment
    {
    public:
        /**
         * @brief Zeichentyp der Pfad-C-Zeichenketten: char unter Unix, wchar_t unter Windows.
         */
        using char_type = fs::path::value_type;

        /**
         * @brief Deleter für mit new[] alloziierte Puffer.
         * @param p Der freizugebende Puffer.
         */
        static void delete_path(char_type* p) noexcept
        {
            delete[] p;
        }

        /**
         * @brief Deleter für mit malloc/realloc alloziierte Puffer (z. B. realpath).
         * @param p Der freizugebende Puffer.
         */
        static void free_path(char_type* p) noexcept
        {
            std::free(p); // NOLINT(cppcoreguidelines-no-malloc)
        }

        /**
         * @brief Deleter für die Pfad-C-Zeichenketten: kapselt einen Funktionszeiger auf die Freigabefunktion.
         *
         * Als eigener Typ (kein nackter Funktionszeiger) ausgeführt, damit std::unique_ptr
         * default-konstruierbar bleibt und nullptr-Rückgaben möglich sind.
         * Standard-Deleter ist delete_path (new[]); für malloc-Puffer wird free_path übergeben.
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
         * @note Die Array-Form von unique_ptr ist für dynamisch dimensionierte
         *       Puffer beabsichtigt; std::array ist zur Laufzeit nicht dimensionierbar.
         */
        using string_pointer = std::unique_ptr<char_type[], path_deleter>; // NOLINT(cppcoreguidelines-avoid-c-arrays)

        /**
         * @brief Alloziiert einen Puffer für eine C-Zeichenkette mit delete_path-Deleter.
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
         * Unter macOS: Resources-Verzeichnis bei gebündelten Anwendungen, sonst share-Verzeichnis.
         * Unter Windows: Gleich dem Binärverzeichnis.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das statische Datenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual string_pointer static_data_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-Datenverzeichnis zurück.
         *
         * Unter Linux: ~/.local/share/\<appname\>.
         * Unter macOS: ~/Library/Application Support/\<appname\> (Bundle) oder ~/.local/share/\<appname\> (CLI).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das Benutzer-Datenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual string_pointer data_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-spezifische Konfigurationsverzeichnis zurück.
         *
         * Unter Linux: ~/.config/\<appname\>.
         * Unter macOS: ~/Library/Preferences/\<appname\> (Bundle) oder ~/.config/\<appname\> (CLI).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das Benutzer-spezifische Konfigurationsverzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer user_config_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-spezifische Cache-Verzeichnis zurück.
         *
         * Unter Linux: ~/.cache/\<appname\>.
         * Unter macOS: ~/Library/Caches/\<appname\> (Bundle) oder ~/.cache/\<appname\> (CLI).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Cache.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das Benutzer-spezifische Cache-Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer cache_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-spezifische Log-Verzeichnis zurück.
         *
         * Unter Linux: ~/.local/state/\<appname\>/log.
         * Unter macOS: ~/Library/Logs/\<appname\> (Bundle) oder ~/.local/state/\<appname\>/log (CLI).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Logs.
         *
         * @param exe_dir Das Verzeichnis der ausführbaren Datei.
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das Benutzer-spezifische Log-Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer log_dir(std::basic_string_view<char_type> exe_dir, std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das temporäre Verzeichnis zurück.
         *
         * Unter Linux: /tmp/\<appname\> oder systemweites Temp-Verzeichnis.
         * Unter macOS: /tmp/\<appname\> oder ~/Library/Caches/TemporaryItems/\<appname\>.
         * Unter Windows: \%TEMP\%/\<appname\>.
         *
         * @param app_name Der Name der Anwendung.
         * @return string_pointer Das temporäre Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual string_pointer temp_dir(std::string_view app_name) const noexcept;

        /**
         * @brief Gibt das Home-Verzeichnis des Benutzers zurück.
         * @return string_pointer Das Home-Verzeichnis als C-Zeichenkette oder nullptr.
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
         * @note Linux-Backend erlaubt nur Lesen von /etc (kleinster gemeinsamer Nenner).
         */
        [[nodiscard]] virtual string_pointer shared_config_dir(std::string_view app_name) const noexcept;
    };
}
