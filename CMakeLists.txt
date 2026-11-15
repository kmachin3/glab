# glab - keyboard profile and lighting switcher for the G-Lab Keyz Elite 400 HE.
#
# Targets:
#   glab_protocol  static library with the keyboard protocol and the key layout
#                  (portable C++17, depends only on hidapi)
#   glab           the Windows tray application (a single, self-contained .exe)
cmake_minimum_required(VERSION 3.21)
project(glab VERSION 0.1.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build optimised release binaries unless told otherwise. (With a single-config
# generator such as Ninja or Makefiles, CMake would otherwise use no optimisation.)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# hidapi talks to the keyboard. It is downloaded and built as a static library
# inside the project, so the final executable has no extra DLLs.
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(HIDAPI_WITH_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    hidapi
    URL https://github.com/libusb/hidapi/archive/refs/tags/hidapi-0.15.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(hidapi)

# The keyboard protocol and the key layout: plain C++17, no Windows API.
add_library(glab_protocol STATIC
    src/protocol/glab_protocol.cpp
    src/protocol/glab_layout.cpp)
target_include_directories(glab_protocol PUBLIC src/protocol)
target_link_libraries(glab_protocol PUBLIC hidapi::hidapi)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(glab_protocol PRIVATE -Wall -Wextra)
endif()

# The Windows application, written against the native Win32 API.
if(WIN32)
    # Generate version.h (used by the About window and the version resource).
    configure_file(src/win/version.h.in "${CMAKE_BINARY_DIR}/generated/version.h" @ONLY)

    add_executable(glab WIN32
        src/win/main.cpp
        src/win/about.cpp
        src/win/apply.cpp
        src/win/config.cpp
        src/win/i18n.cpp
        src/win/import.cpp
        src/win/settings.cpp
        src/win/system.cpp
        src/win/glab.rc)
    # The build date (build_info.h) is refreshed on every build. The custom target
    # has no output file, so it always runs; the header is created once here so
    # it exists before the first compilation.
    set(BUILD_INFO_HEADER "${CMAKE_BINARY_DIR}/generated/build_info.h")
    set(BUILD_INFO_COMMAND "${CMAKE_COMMAND}" "-DOUT=${BUILD_INFO_HEADER}"
        -P "${CMAKE_SOURCE_DIR}/cmake/build_info.cmake")
    execute_process(COMMAND ${BUILD_INFO_COMMAND})
    add_custom_target(glab_build_info ALL COMMAND ${BUILD_INFO_COMMAND}
        COMMENT "Updating the build date" VERBATIM)
    add_dependencies(glab glab_build_info)

    target_include_directories(glab PRIVATE src/win "${CMAKE_BINARY_DIR}/generated")
    target_compile_definitions(glab PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(glab PRIVATE glab_protocol
        comctl32 comdlg32 shell32 user32 gdi32 advapi32)

    if(MINGW)
        # Warn about suspicious code, optimise for size and link everything
        # statically: no runtime DLLs.
        target_compile_options(glab PRIVATE -Wall -Wextra $<$<CONFIG:Release>:-Os>)
        target_link_options(glab PRIVATE -static -municode $<$<CONFIG:Release>:-s>)
    endif()
endif()
