/**
 * @file
 * @brief Liste der gefundenen Konfigurationsdateien (pfadfinder:config_file_list)
 * @author Martin Fehrs
 */

module;

#include <array>
#include <cstddef>
#include <filesystem>
#include <iterator>
#include <stdexcept>
#include <utility>

export module pfadfinder:config_file_list;

namespace fs = std::filesystem;

namespace pfadfinder
{

    /**
     * @brief Hält bis zu zwei Konfigurationsdatei-Pfade auf dem Stack.
     *
     * Die Klasse kapselt das Ergebnis von application_environment::config_files().
     * Alle Elemente liegen im Objekt selbst, eine Heap-Allokation durch den Container
     * findet nicht statt.
     *
     * @note push_back ist privat und darf ausschließlich von application_environment
     * aufgerufen werden. Es gibt keine weiteren Schreibfunktionalitäten; der
     * lesende Zugriff erfolgt ausschließlich über const-Methoden.
     */
    export class config_file_list
    {
    public:
        using value_type = fs::path;
        using size_type = std::size_t;
        using const_reference = const fs::path&;
        using const_iterator = const fs::path*;

        config_file_list() = default;

        /** @brief Gibt die Anzahl der enthaltenen Pfade zurück (0, 1 oder 2). */
        [[nodiscard]] size_type size() const noexcept
        {
            return count;
        }

        /** @brief Gibt die feste Kapazität von 2 zurück. */
        [[nodiscard]] static constexpr size_type capacity() noexcept
        {
            return 2;
        }

        /** @brief Prüft, ob die Liste leer ist. */
        [[nodiscard]] bool empty() const noexcept
        {
            return count == 0;
        }

        /** @brief Zugriff auf den Pfad an der Stelle index (ohne Bereichsprüfung). */
        const_reference operator[](size_type index) const
        {
            return elements[index];
        }

        /** @brief Gibt einen konstanten Iterator auf das erste Element zurück. */
        const_iterator begin() const noexcept
        {
            return elements.data();
        }

        /** @brief Gibt einen konstanten Iterator auf das erste Element zurück. */
        const_iterator cbegin() const noexcept
        {
            return elements.data();
        }

        /** @brief Gibt einen konstanten Iterator auf das Ende (Element hinter dem letzten) zurück. */
        const_iterator end() const noexcept
        {
            return std::next(elements.data(), static_cast<std::ptrdiff_t>(count));
        }

        /** @brief Gibt einen konstanten Iterator auf das Ende zurück. */
        const_iterator cend() const noexcept
        {
            return std::next(elements.data(), static_cast<std::ptrdiff_t>(count));
        }

    private:
        template <typename system_environment>
        friend class application_environment;

        /**
         * @brief Hängt einen Pfad an das Ende der Liste an.
         * @throws std::length_error Wenn bereits 2 Pfade enthalten sind.
         * @note Privat: nur application_environment darf diese Methode aufrufen.
         */
        void push_back(const fs::path& path)
        {
            if (count == capacity())
                throw std::length_error{ "config_file_list capacity exceeded" };
            elements[count++] = path;
        }

        /**
         * @brief Hängt einen Pfad per Move an das Ende der Liste an.
         * @throws std::length_error Wenn bereits 2 Pfade enthalten sind.
         * @note Privat: nur application_environment darf diese Methode aufrufen.
         */
        void push_back(fs::path&& path)
        {
            if (count == capacity())
                throw std::length_error{ "config_file_list capacity exceeded" };
            elements[count++] = std::move(path);
        }

        std::array<fs::path, 2> elements;
        size_type count = 0;
    };

}
