import os

from conan import ConanFile
from conan.tools.cmake import CMakeConfigDeps, cmake_layout
from conan.tools.files import save


class PfadfinderConan(ConanFile):
    settings = "os", "arch", "compiler", "build_type"

    options = {"docs": [True, False]}
    # Default True: Der build-Job soll doxygen im Graphen haben, damit sicher
    # ist, dass die Doku nach Codeänderungen noch generiert werden kann.
    # Der clang-tidy-Job übergibt -o=docs=False.
    default_options = {"docs": True}

    def requirements(self):
        self.requires("catch2/3.6.0")
        # cmake und ninja bewusst nicht als tool_requires: conan_provider.cmake
        # kann sie nicht in den PATH legen, bevor CMake sie braucht (cmake
        # läuft bereits, ninja wird beim Generieren im System-PATH gesucht).
        if self.options.docs:
            self.tool_requires("doxygen/1.17.0")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        # Kein CMakeToolchain: CMake erkennt den Compiler selbst (z.B. cl via
        # VS-Installation), conan_provider.cmake ruft conan install beim
        # ersten find_package() automatisch auf.
        CMakeConfigDeps(self).generate()
        if self.options.docs:
            # Nur das tatsächlich benötigte Tool (doxygen) in CMAKE_PROGRAM_PATH
            # eintragen. conan_provider.cmake liest conan_tool_paths.cmake aus
            # dem Generators-Ordner ein, damit find_package(Doxygen) das conan-
            # doxygen per FindDoxygen/find_program findet (das doxygen-Rezept
            # selbst setzt cmake_find_mode=none).
            doxygen = self.dependencies.build["doxygen"]
            bindir = os.path.join(doxygen.package_folder, doxygen.cpp_info.bindirs[0])
            save(self, "conan_tool_paths.cmake",
                 'set(_conan_tool_path "$CACHE{CMAKE_PROGRAM_PATH}")\n'
                 f'list(APPEND _conan_tool_path "{bindir.replace(chr(92), "/")}")\n'
                 'list(REMOVE_DUPLICATES _conan_tool_path)\n'
                 'set(CMAKE_PROGRAM_PATH "${_conan_tool_path}" CACHE INTERNAL '
                 '"conan tool paths (tool_requires bin dirs)" FORCE)\n'
                 'unset(_conan_tool_path)\n')
