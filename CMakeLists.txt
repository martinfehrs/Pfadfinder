cmake_minimum_required(VERSION 4.3)

project(Pfadfinder
    VERSION 0.9.0
    DESCRIPTION "Projekt zur Bestimmung des Binärverzeichnisses der laufenden Anwendung"
    LANGUAGES CXX
)

option(PFADFINDER_ENABLE_ASAN "AddressSanitizer für Bibliothek und Catch2-Tests aktivieren" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# KOMPILIERUNG
# ============================================================================

# C++23-Standard aktivieren (ohne Erweiterungen: gnu++23 definiert z.B. das
# Makro "unix", was mit dem Modul-Partitionsnamen unix kollidiert)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(enable_compiler_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    else()
        message(FATAL_ERROR "Warnstufen werden von diesem Compiler nicht unterstützt.")
    endif()
endfunction()

# Statische Bibliothek mit Modul-Dateisatz erstellen
add_library(pfadfinder STATIC)
enable_compiler_warnings(pfadfinder)

if(PFADFINDER_ENABLE_ASAN)
    if(MSVC)
        target_compile_options(pfadfinder PRIVATE /fsanitize=address)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(pfadfinder PRIVATE -fsanitize=address)
    else()
        message(FATAL_ERROR "AddressSanitizer wird von diesem Compiler nicht unterstützt.")
    endif()
endif()

# Moduldateien in FILE_SET CXX_MODULES
target_sources(pfadfinder PUBLIC
    FILE_SET CXX_MODULES
        FILES src/pfadfinder.cppm
              src/config_list.cppm
              src/errors.cppm
              src/system_environment.cppm
)

target_sources(pfadfinder PRIVATE src/path_deleter.cpp)

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_sources(pfadfinder PRIVATE src/windows_system_environment.cpp)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    target_sources(pfadfinder PRIVATE src/macos_system_environment.cpp)
    target_sources(pfadfinder PRIVATE FILE_SET private_modules TYPE CXX_MODULES FILES src/unix.cppm)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(pfadfinder PRIVATE src/linux_system_environment.cpp)
    target_sources(pfadfinder PRIVATE FILE_SET private_modules TYPE CXX_MODULES FILES src/unix.cppm)
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

# Compiler-Features setzen
target_compile_features(pfadfinder PUBLIC cxx_std_23)

# Microsoft GSL (header-only): wird nur in privaten Implementierungsdateien
# verwendet (z.B. gsl::at im Backend), die öffentliche Schnittstelle bleibt
# standardrein. PRIVATE mit BUILD_INTERFACE, damit GSL weder in der
# Schnittstelle noch im Install-Export auftaucht (bei statischen Bibliotheken
# würde ein bloßes PRIVATE sonst als $<LINK_ONLY:...> mit exportiert).
find_package(Microsoft.GSL REQUIRED)
target_link_libraries(pfadfinder PRIVATE $<BUILD_INTERFACE:Microsoft.GSL::GSL>)

# ============================================================================
# TESTS
# ============================================================================

# Testing aktivieren
enable_testing()

# Test-Verzeichnis hinzufügen
add_subdirectory(tests)

# ============================================================================
# INSTALLATION
# ============================================================================
include(GNUInstallDirs)

# Paketbeschreibung erfolgt als CPS-Datei ueber install(PACKAGE_INFO) (siehe unten);
# die fruehere Config-Vorlage cmake/pfadfinderConfig.cmake.in wurde entfernt.

# Bibliothek installieren
install(TARGETS pfadfinder
    EXPORT pfadfinderTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pfadfinder
)

# Paketbeschreibung als CPS-Datei (.cps) statt Config+Targets (CMake >= 4.3).
# CXX_MODULES_DIRECTORY ist Pflicht: Nur so landen die Modul-Metadaten
# (cpp_module_metadata mit modules.json) in der Beschreibung, und Konsumenten
# koennen die C++-Module importieren (im Spike mit CMake 4.5.2 verifiziert).
install(PACKAGE_INFO pfadfinder
    EXPORT pfadfinderTargets
    VERSION ${PROJECT_VERSION}
    DESCRIPTION "${PROJECT_DESCRIPTION}"
    CXX_MODULES_DIRECTORY modules
)

# pkg-config Datei installieren (nur für Linux/macOS)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Windows")
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/pfadfinder.pc.in
        ${CMAKE_CURRENT_BINARY_DIR}/pfadfinder.pc
        @ONLY
    )
    
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/pfadfinder.pc
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
    )
endif()

# ============================================================================
# DOKUMENTATIONSGENERIERUNG
# ============================================================================

# Doxygen-Dokumentationsziel (separates Ziel, nicht standardmäßig erstellt)
# Nur wenn Doxygen verfügbar ist (z. B. nicht im clang-tidy-Job)
find_package(Doxygen 1.17 QUIET)

# Kleines C++-Programm zum Entfernen von Kommentaren aus Quelldateien erstellen
# (unabhängig von Doxygen, damit clang-tidy es prüfen kann)
add_executable(filter_comments EXCLUDE_FROM_ALL docs/filter_comments.cpp)
enable_compiler_warnings(filter_comments)
target_compile_features(filter_comments PRIVATE cxx_std_23)

if(DOXYGEN_FOUND)

# Theme doxygen-awesome-css abrufen
include(FetchContent)
FetchContent_Declare(
    doxygen-awesome-css
    URL https://github.com/jothepro/doxygen-awesome-css/archive/refs/heads/main.zip
)
FetchContent_MakeAvailable(doxygen-awesome-css)
FetchContent_GetProperties(doxygen-awesome-css SOURCE_DIR AWESOME_CSS_DIR)

# Ausgabeverzeichnisse für deutsche und englische Dokumentation setzen
set(DOXYGEN_OUTPUT_DIR_DE ${CMAKE_CURRENT_BINARY_DIR}/docs/doxygen/de)
set(DOXYGEN_OUTPUT_DIR_EN ${CMAKE_CURRENT_BINARY_DIR}/docs/doxygen/en)

# Deutsche Doxyfile-Vorlage mit Pfad zu awesome-css konfigurieren
set(DOXYGEN_OUTPUT_DIR ${DOXYGEN_OUTPUT_DIR_DE})
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile_de.in
    ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile_de
)

# README.md für die englische Dokumentation filtern (Zeilen vor # Pfadfinder entfernen)
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/README.md README_CONTENT)
string(FIND "${README_CONTENT}" "# Pfadfinder" TITLE_POS)
if(NOT TITLE_POS EQUAL -1)
    string(SUBSTRING "${README_CONTENT}" "${TITLE_POS}" -1 README_DOXYGEN)
else()
    set(README_DOXYGEN "${README_CONTENT}")
endif()
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/README_doxygen.md "${README_DOXYGEN}")

# Englische Doxyfile-Vorlage mit Pfad zu awesome-css konfigurieren
set(DOXYGEN_OUTPUT_DIR ${DOXYGEN_OUTPUT_DIR_EN})

# Gefiltertes Quellverzeichnis für die englische Dokumentation erstellen
set(FILTERED_SRC_EN_DIR ${CMAKE_CURRENT_BINARY_DIR}/src_filtered_en)

# Eigenes Ziel zum Entfernen von Kommentaren aus Quelldateien
add_custom_target(filter_sources
    COMMAND ${CMAKE_COMMAND} -E remove -f ${FILTERED_SRC_EN_DIR}/*
    COMMAND filter_comments ${CMAKE_CURRENT_SOURCE_DIR}/src ${FILTERED_SRC_EN_DIR}
    COMMENT "Creating filtered source files for English doxygen"
    DEPENDS filter_comments
    VERBATIM
)

# Ausgabeverzeichnis für englische Doxygen-Dokumentation setzen
set(DOXYGEN_OUTPUT_DIR ${DOXYGEN_OUTPUT_DIR_EN})
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile_en.in
    ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile_en
)

# Eigenes Ziel für die deutsche Dokumentation hinzufügen
add_custom_target(docs-de
    # Zuerst das Ausgabeverzeichnis erstellen
    COMMAND ${CMAKE_COMMAND} -E make_directory ${DOXYGEN_OUTPUT_DIR_DE}
    COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile_de
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating German API documentation with Doxygen"
    VERBATIM
)

# Eigenes Ziel für die englische Dokumentation hinzufügen
add_custom_target(docs-en
    # Zuerst das Ausgabeverzeichnis erstellen
    COMMAND ${CMAKE_COMMAND} -E make_directory ${DOXYGEN_OUTPUT_DIR_EN}
    COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile_en
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating English API documentation with Doxygen"
    DEPENDS filter_sources
    VERBATIM
)

# Kombiniertes Ziel für beide Sprachen hinzufügen
add_custom_target(docs
    DEPENDS docs-de docs-en
    COMMENT "Generating API documentation in both German and English"
)

endif()

# ============================================================================
# PACKETIERUNG
# ============================================================================
include(CPack)
