# Wird über CMAKE_PROJECT_TOP_LEVEL_INCLUDES vor project() eingebunden.
# Auf macOS apple-clang vermeiden (keine C++20-Modulunterstützung): stattdessen
# clang/clang++ aus dem PATH verwenden. In der CI und lokal muss dazu LLVM 22
# vorne im PATH stehen (z. B. export PATH="$(brew --prefix llvm@22)/bin:$PATH"),
# sonst löst clang wieder zu /usr/bin/clang (apple-clang) auf.
# Explizit gesetzte Compiler (-D oder ENV) werden nicht überschrieben.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    if(NOT DEFINED CMAKE_C_COMPILER)
        set(CMAKE_C_COMPILER clang)
    endif()
    if(NOT DEFINED CMAKE_CXX_COMPILER)
        set(CMAKE_CXX_COMPILER clang++)
    endif()
endif()
