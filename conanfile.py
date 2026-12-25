from conan import ConanFile
from conan.tools.cmake import CMakeConfigDeps, cmake_layout


class PfadfinderConan(ConanFile):
    settings = "os", "arch", "compiler", "build_type"

    options = {"docs": [True, False]}
    # Default True: Der build-Job soll doxygen im Graphen haben, damit sicher
    # ist, dass die Doku nach Codeänderungen noch generiert werden kann.
    # Der clang-tidy-Job übergibt -o=docs=False.
    default_options = {"docs": True}

    def requirements(self):
        self.requires("catch2/3.6.0")
        # Header-only: liefert gsl::index, gsl::at, gsl::narrow u.a. für die
        # Bounds-Konvention (Größen size_t, Indizes gsl::index, Zugriffe gsl::at).
        self.requires("ms-gsl/5.0.1")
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
        # ersten find_package() automatisch auf. Der lokale Patch im Provider
        # trägt die bin-Ordner der tool_requires in CMAKE_PROGRAM_PATH ein,
        # damit find_package(Doxygen) das conan-doxygen per FindDoxygen findet
        # (das doxygen-Rezept selbst setzt cmake_find_mode=none).
        CMakeConfigDeps(self).generate()
