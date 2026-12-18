/**
 * @file
 * @brief Klasse für Systemumgebungs-Pfadermittlung (pfadfinder:system_environment)
 * @author Martin Fehrs
 */

module;

#include <filesystem>
#include <memory>
#include <string>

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
     * Alle Methoden sind ausnahmefrei (noexcept) und liefern den Pfad als dynamisch
     * alloziierte, nullterminierte C-Zeichenkette beliebiger Länge zurück. Bei Misserfolg
     * wird nullptr zurückgegeben. Auch die Parameter exe_dir und app_name werden als
     * nullterminierte C-Zeichenketten übergeben und dürfen nicht nullptr sein.
     *
     * @note Da die Methoden noexcept sind, dürfen die Implementierungen keine werfenden
     *       Operationen verwenden (keine fs::path-Operationen, keine std::string-
     *       Konvertierungen). Allokationen erfolgen ausschließlich über new(std::nothrow).
     *
     * @note Der Zeichentyp der C-Zeichenkette ist std::filesystem::path::value_type
     *       (char unter Unix, wchar_t unter Windows), sodass sich das Ergebnis ohne
     *       Neukodierung in einen std::filesystem::path umwandeln lässt. Der Parameter
     *       app_name ist unter Windows als UTF-8 kodiert.
     */
    export class default_system_environment
    {
    public:
        default_system_environment() = default;

        /** @brief Virtueller Destruktor für korrekte Ableitung. */
        virtual ~default_system_environment() = default;

        default_system_environment(const default_system_environment&) = default;
        default_system_environment& operator=(const default_system_environment&) = default;
        default_system_environment(default_system_environment&&) = default;
        default_system_environment& operator=(default_system_environment&&) = default;

        /**
         * @brief Gibt den vollständigen Pfad zur ausführbaren Datei zurück.
         * @return std::unique_ptr<fs::path::value_type[]> Der absolute Pfad zur ausführbaren Datei als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> executable_path() const noexcept;

        /**
         * @brief Gibt das statische Datenverzeichnis zurück.
         * 
         * Unter Linux: /usr/share/\<appname\> (abgeleitet vom Binärverzeichnis).
         * Unter macOS: Resources-Verzeichnis bei gebündelten Anwendungen, sonst share-Verzeichnis.
         * Unter Windows: Gleich dem Binärverzeichnis.
         * 
         * @param exe_dir Das Verzeichnis der ausführbaren Datei als nullterminierte C-Zeichenkette (fs::path::value_type, nicht nullptr).
         * @param app_name Der Name der Anwendung als nullterminierte C-Zeichenkette (UTF-8 unter Windows, nicht nullptr).
         * @return std::unique_ptr<fs::path::value_type[]> Das statische Datenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> static_data_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-Datenverzeichnis zurück.
         * 
         * Unter Linux: ~/.local/share/\<appname\>.
         * Unter macOS: ~/Library/Application Support/\<appname\> (Bundle) oder ~/.local/share/\<appname\> (CLI).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         * 
         * @param exe_dir Das Verzeichnis der ausführbaren Datei als nullterminierte C-Zeichenkette (fs::path::value_type, nicht nullptr).
         * @param app_name Der Name der Anwendung als nullterminierte C-Zeichenkette (UTF-8 unter Windows, nicht nullptr).
         * @return std::unique_ptr<fs::path::value_type[]> Das Benutzer-Datenverzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> data_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-spezifische Konfigurationsverzeichnis zurück.
         * 
         * Unter Linux: ~/.config/\<appname\>.
         * Unter macOS: ~/Library/Preferences/\<appname\> (Bundle) oder ~/.config/\<appname\> (CLI).
         * Unter Windows: \%APPDATA\%/\<appname\>.
         * 
         * @param exe_dir Das Verzeichnis der ausführbaren Datei als nullterminierte C-Zeichenkette (fs::path::value_type, nicht nullptr).
         * @param app_name Der Name der Anwendung als nullterminierte C-Zeichenkette (UTF-8 unter Windows, nicht nullptr).
         * @return std::unique_ptr<fs::path::value_type[]> Das Benutzer-spezifische Konfigurationsverzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> user_config_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-spezifische Cache-Verzeichnis zurück.
         * 
         * Unter Linux: ~/.cache/\<appname\>.
         * Unter macOS: ~/Library/Caches/\<appname\> (Bundle) oder ~/.cache/\<appname\> (CLI).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Cache.
         * 
         * @param exe_dir Das Verzeichnis der ausführbaren Datei als nullterminierte C-Zeichenkette (fs::path::value_type, nicht nullptr).
         * @param app_name Der Name der Anwendung als nullterminierte C-Zeichenkette (UTF-8 unter Windows, nicht nullptr).
         * @return std::unique_ptr<fs::path::value_type[]> Das Benutzer-spezifische Cache-Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> cache_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept;

        /**
         * @brief Gibt das Benutzer-spezifische Log-Verzeichnis zurück.
         * 
         * Unter Linux: ~/.local/state/\<appname\>/log.
         * Unter macOS: ~/Library/Logs/\<appname\> (Bundle) oder ~/.local/state/\<appname\>/log (CLI).
         * Unter Windows: \%LOCALAPPDATA\%/\<appname\>/Logs.
         * 
         * @param exe_dir Das Verzeichnis der ausführbaren Datei als nullterminierte C-Zeichenkette (fs::path::value_type, nicht nullptr).
         * @param app_name Der Name der Anwendung als nullterminierte C-Zeichenkette (UTF-8 unter Windows, nicht nullptr).
         * @return std::unique_ptr<fs::path::value_type[]> Das Benutzer-spezifische Log-Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> log_dir(const fs::path::value_type* exe_dir, const char* app_name) const noexcept;

        /**
         * @brief Gibt das temporäre Verzeichnis zurück.
         * 
         * Unter Linux: /tmp/\<appname\> oder systemweites Temp-Verzeichnis.
         * Unter macOS: /tmp/\<appname\> oder ~/Library/Caches/TemporaryItems/\<appname\>.
         * Unter Windows: \%TEMP\%/\<appname\>.
         * 
         * @param app_name Der Name der Anwendung als nullterminierte C-Zeichenkette (UTF-8 unter Windows, nicht nullptr).
         * @return std::unique_ptr<fs::path::value_type[]> Das temporäre Verzeichnis als C-Zeichenkette oder nullptr.
         * @note Umgebungsvariablen zur Pfadüberschreibung werden nicht berücksichtigt.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> temp_dir(const char* app_name) const noexcept;

        /**
         * @brief Gibt das Home-Verzeichnis des Benutzers zurück.
         * @return std::unique_ptr<fs::path::value_type[]> Das Home-Verzeichnis als C-Zeichenkette oder nullptr.
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> home_dir() const noexcept;

        /**
         * @brief Gibt das geteilte Konfigurationsverzeichnis zurück.
         * 
         * Unter Linux: /etc/\<appname\>.
         * Unter macOS: /Library/Preferences/\<appname\>.
         * Unter Windows: \%ALLUSERSAPPDATA\%/\<appname\>.
         * 
         * @param app_name Der Name der Anwendung als nullterminierte C-Zeichenkette (UTF-8 unter Windows, nicht nullptr).
         * @return std::unique_ptr<fs::path::value_type[]> Das geteilte Konfigurationsverzeichnis als C-Zeichenkette oder nullptr.
         * 
         * @note Linux-Backend erlaubt nur Lesen von /etc (kleinster gemeinsamer Nenner).
         */
        [[nodiscard]] virtual std::unique_ptr<fs::path::value_type[]> shared_config_dir(const char* app_name) const noexcept;
    };
}
