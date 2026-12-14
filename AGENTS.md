# AGENTS.md – Projektspezifische Regeln für Pfadfinder

Die globalen Regeln in `~/.vibe/AGENTS.md` gelten zusätzlich und werden hier nicht wiederholt.
Dieses Projekt ist in `LIESMICH.md` beschrieben (C++20-Modul-Bibliothek zur plattformübergreifenden
Bestimmung von Anwendungsverzeichnissen).

## Build und Tests

- Abhängigkeiten installiert `cmake/conan_provider.cmake` automatisch beim ersten `find_package()`.
  Ein explizites `conan install` oder `conan profile detect` ist nicht nötig.
- Vor jedem `conan`- oder `cmake`-Aufruf `LD_LIBRARY_PATH` leeren (`unset LD_LIBRARY_PATH`).
- Presets: `conan-release`, `conan-debug`, `conan-tidy`.
- Tests: `cmake --build --preset=conan-release --target test`

## macOS

- Apple Clang unterstützt keine ausreichende C++-Modulunterstützung. Daher wird LLVM Clang verwendet:
  `brew install llvm` und `export PATH="$(brew --prefix llvm)/bin:$PATH"`.
  Das Preset setzt den Compiler über `cmake/darwin_llvm.cmake` automatisch.

## clang-tidy

- `.clang-tidy` wird schrittweise um einzelne `cppcoreguidelines-*`-Regeln erweitert:
  ein Feature-Zweig pro Regel (`feature/clang-tidy-<regelname>`), ein Pull Request gegen `main`.
- Lokale Verifikation vor dem Push:
  ```bash
  unset LD_LIBRARY_PATH && rm -rf build
  PATH=/usr/lib/llvm-22/bin:$PATH cmake --preset=conan-tidy -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
  cmake --build --preset=conan-tidy
  cmake --build --preset=conan-tidy --target filter_comments   # Moduldateien für clang-tidy erzeugen
  PATH=/usr/lib/llvm-22/bin:$PATH run-clang-tidy -p build -warnings-as-errors='*'
  ```
  Das Target `filter_comments` muss gebaut werden, sonst meldet clang-tidy fehlende Moduldateien.
- Der Systemheader-Filter (`HeaderFilter`) in `.clang-tidy` darf nicht entfernt werden.
- Bei neuen Regeln ggf. betroffene Code-Stellen fixen, bevor der PR grün wird.

## CI / Branch Protection

- Erforderliche Checks: `build` (Release auf ubuntu-26.04, windows-2022, macos-26),
  `clang-tidy` (je Betriebssystem) und `build-docs`.
- PRs gegen `main` werden per Squash-Merge übernommen.

## Git

- Niemals direkt auf `main` arbeiten; Feature-Zweige verwenden (`feature/<kurz-beschreibung>`).
- Vor dem Merge auf neuesten `main` rebasen, nie mergen.
- Commit-Nachrichten auf Deutsch, ohne Hinweise auf KI-Werkzeuge.
