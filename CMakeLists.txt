# Oldest CMake version that can build this project
cmake_minimum_required(VERSION 3.20)
# Allow choosing the MSVC runtime with the variable below
cmake_policy(SET CMP0091 NEW)
# Static MSVC runtime, so users don't need the Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# Project name, version and language
project(BinaryFetch VERSION 1.0.0 DESCRIPTION "A system information and hardware monitoring tool" LANGUAGES CXX)

# Require standard C++17, without compiler extensions
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Folder shortcuts, all relative to this file
set(ROOT      "${CMAKE_CURRENT_SOURCE_DIR}/src/BinaryFetch")
set(CPP       "${ROOT}/cpp")
set(INC       "${ROOT}/include")
set(DEPS      "${ROOT}/dependencies")
set(RESOURCES "${ROOT}/resources")
set(NVAPI     "${DEPS}/Windows/NVAPI/nvapi-main")
set(NVML      "${DEPS}/Linux/NVML/usr/include")
set(STB       "${DEPS}/Windows/stb_image")

# One entry point, plus code shared by both systems
set(SOURCES "${CPP}/main.cpp" "${CPP}/neutral/PixelEncoders.cpp")
# Headers are listed only so they show up in Visual Studio
file(GLOB_RECURSE HEADERS "${INC}/core/*.h*" "${INC}/compact/*.h" "${INC}/detailed/*.h")

# Compact modules, same file names on both systems
set(COMPACT CompactAudio CompactCPU CompactGPU CompactMemory CompactNetwork CompactOS
            CompactPerformance CompactScreen CompactSystem CompactUser compact_disk_info TimeInfo)
# Detailed modules, same file names on both systems
set(DETAILED CPUInfo DisplayInfo DtailedGPUInfo ExtraInfo GPUInfo Helpers MemoryInfo NetworkInfo
             OSInfo PerformanceInfo personalization_info StorageInfo SystemInfo UserInfo)
# Core modules present on both systems
set(CORE AsciiArt config_management Image Gif Video)

# Pick the source folder for this system
if(WIN32)
    set(OS_DIR "${CPP}/windows")
elseif(UNIX AND NOT APPLE)
    set(OS_DIR "${CPP}/Linux")
    # Linux also has the built-in distro art
        list(APPEND CORE linux_ascii_database)
else()
    # Stop early on systems that aren't supported yet
    message(FATAL_ERROR "BinaryFetch supports Windows and Linux only")
endif()

# Turn each module name into a full file path
foreach(group core compact detailed)
    string(TOUPPER ${group} list_name)
    foreach(name IN LISTS ${list_name})
        list(APPEND SOURCES "${OS_DIR}/${group}/${name}.cpp")
    endforeach()
endforeach()

# Windows resources: icon, embedded config and version info
if(WIN32)
    enable_language(RC)
    list(APPEND SOURCES "${RESOURCES}/binary_fetch_v1.rc" "${RESOURCES}/resources.rc" "${RESOURCES}/version_info.rc")
endif()

# Create the program from the files collected above
add_executable(BinaryFetch ${SOURCES} ${HEADERS})

# Where #include looks for headers
target_include_directories(BinaryFetch PRIVATE
    "${INC}" "${INC}/core" "${INC}/compact" "${INC}/detailed" "${DEPS}" "${STB}")

if(WIN32)
    # NVIDIA's library is required on Windows
    if(NOT EXISTS "${NVAPI}/amd64/nvapi64.lib")
        message(FATAL_ERROR "Missing: ${NVAPI}/amd64/nvapi64.lib")
    endif()
    target_include_directories(BinaryFetch PRIVATE "${NVAPI}")
    # Macros the Windows code expects
    target_compile_definitions(BinaryFetch PRIVATE
        NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE
        _HAS_STD_BYTE=0 BINARYFETCH_HAS_NVAPI)
    # Windows system libraries plus NVAPI
    target_link_libraries(BinaryFetch PRIVATE
        user32 shell32 advapi32 psapi iphlpapi wbemuuid ole32 oleaut32 version
        "${NVAPI}/amd64/nvapi64.lib")
else()
    # Read the default config so it can be baked into the program
    set(BINARYFETCH_DEFAULT_JSONC "${RESOURCES}/Default_JSON_theme_windows_RC/Default_BinaryFetch_Config.jsonc")
    file(READ "${BINARYFETCH_DEFAULT_JSONC}" BINARYFETCH_DEFAULT_JSONC_CONTENT)
    # Write that text into a generated header
    configure_file("${ROOT}/CMake/embedded_config.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/generated/embedded_default_config.h" @ONLY)
    # Re-run CMake whenever the default config changes
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BINARYFETCH_DEFAULT_JSONC}")
    target_include_directories(BinaryFetch PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

    # Threads and the dynamic loader (used to open NVIDIA's library at runtime)
    find_package(Threads REQUIRED)
    target_link_libraries(BinaryFetch PRIVATE Threads::Threads ${CMAKE_DL_LIBS})

    # Enable NVIDIA details only if the bundled header exists
    if(EXISTS "${NVML}/nvml.h")
        target_include_directories(BinaryFetch PRIVATE "${NVML}")
        target_compile_definitions(BinaryFetch PRIVATE BINARYFETCH_HAS_NVML)
    endif()
endif()

# Compiler warnings, plus UTF-8 and strict mode on MSVC
if(MSVC)
    target_compile_options(BinaryFetch PRIVATE /utf-8 /W4 /permissive-)
else()
    target_compile_options(BinaryFetch PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Put the program in bin/, bin/Debug or bin/Release
set_target_properties(BinaryFetch PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY         "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_BINARY_DIR}/bin/Debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin/Release")

# Start the Visual Studio debugger in the project folder
if(MSVC)
    set_property(TARGET BinaryFetch PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# Short summary shown while configuring
message(STATUS "BinaryFetch ${PROJECT_VERSION} for ${CMAKE_SYSTEM_NAME} (${CMAKE_CXX_COMPILER_ID})")
if(NOT WIN32)
    option(BF_BUNDLE_FFMPEG "Embed ffmpeg and ffprobe" ON)
    if(BF_BUNDLE_FFMPEG)
        include("${ROOT}/CMake/BundleFFmpeg.cmake")
    else()
        # Stub bundledTool() returns "", so the system FFmpeg is used
        target_sources(BinaryFetch PRIVATE "${CPP}/Linux/core/bundled_ffmpeg.cpp")
    endif()
endif()