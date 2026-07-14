cmake_minimum_required(VERSION 3.14)
project(DepScan LANGUAGES CXX C)

# Use C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# -------------------------------
# Warning flags (GCC/Clang)
# -------------------------------
add_library(project_warnings INTERFACE)

target_compile_options(project_warnings INTERFACE
  -Wall
  -Wextra
  -Wpedantic
  -Wconversion
  -Wshadow
  -Wsign-conversion
  -Wswitch-enum
  -Wnull-dereference
  $<$<OR:$<CXX_COMPILER_ID:Clang>,$<C_COMPILER_ID:Clang>>:-Wno-static-local-in-inline>
  $<$<COMPILE_LANGUAGE:CXX>:-include ${CMAKE_SOURCE_DIR}/include/logger/logger.h>
)

# -------------------------------
# Source variables
# -------------------------------

# Executable-only sources
set(APP_SOURCES
  src/Config.cpp
  src/data/Output.cpp
  src/GlobMatcher.cpp
  src/PathStripper.cpp
  src/languages/impl/cpp/CppLanguage.cpp
  src/languages/impl/cpp/TsLanguage.cpp
  src/languages/LanguagesFactory.cpp
  src/main.cpp
  src/mainPipeline.cpp
  src/RelaxedAllowMap.cpp
  src/utils/d2.cpp
  src/utils/file.cpp
  src/utils/json.cpp
  src/utils/special.cpp
  src/utils/str.cpp
  include/yyjsonWrap/yyjson/yyjson.c
)

# -------------------------------
# mstch (mustache templates)
# -------------------------------
add_subdirectory(include/mustache/src)

# -------------------------------
# -------------------------------
add_executable(DepScan)
set_target_properties(DepScan PROPERTIES OUTPUT_NAME DepScan)

# Executable sources
target_sources(DepScan
  PRIVATE
  ${APP_SOURCES}
)

# Executable include directories
target_include_directories(DepScan
  PUBLIC
  src
  include
)

# Link executable to warning flags
target_link_libraries(DepScan PRIVATE project_warnings mstch)

# -------------------------------
# Installation
# -------------------------------

# Install binary
install(TARGETS DepScan
  RUNTIME DESTINATION bin
)
