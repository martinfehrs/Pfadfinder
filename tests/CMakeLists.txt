find_package(Catch2 REQUIRED)
include(Catch)
enable_testing()

# Test-Executable erstellen
add_executable(test_pfadfinder)
enable_compiler_warnings(test_pfadfinder)
target_compile_definitions(test_pfadfinder PRIVATE CATCH_CONFIG_NO_COUNTER)

if(PFADFINDER_ENABLE_ASAN)
    if(MSVC)
        target_compile_options(test_pfadfinder PRIVATE /fsanitize=address)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test_pfadfinder PRIVATE -fsanitize=address)
        target_link_options(test_pfadfinder PRIVATE -fsanitize=address)
    else()
        message(FATAL_ERROR "AddressSanitizer wird von diesem Compiler nicht unterstützt.")
    endif()
endif()

target_sources(test_pfadfinder
    PRIVATE
        FILE_SET CXX_MODULES
        FILES
            env_guard.cppm
)

target_sources(test_pfadfinder
    PRIVATE
        test_pfadfinder.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_sources(test_pfadfinder
        PRIVATE
            env_guard_windows.cpp
            windows_environment_tests.cpp
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(test_pfadfinder
        PRIVATE
            env_guard_posix.cpp
            linux_environment_tests.cpp
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    target_sources(test_pfadfinder
        PRIVATE
            env_guard_posix.cpp
            macos_environment_tests.cpp
    )
endif()

# CTest-Integration für Catch2
catch_discover_tests(test_pfadfinder)

# Benötigte Bibliotheken verlinken
target_link_libraries(test_pfadfinder PRIVATE
    pfadfinder
    Catch2::Catch2
    Catch2::Catch2WithMain
)

# C++23 für Tests aktivieren
target_compile_features(test_pfadfinder PRIVATE cxx_std_23)

# Installationstest: prüft find_package() in externem Projekt
add_test(NAME install_test
    COMMAND ${CMAKE_COMMAND}
        "-DPFADFINDER_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
        "-DPFADFINDER_BUILD_DIR=${CMAKE_BINARY_DIR}"
        "-DPFADFINDER_GENERATOR=${CMAKE_GENERATOR}"
        "-DPFADFINDER_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/run_install_test.cmake"
)
