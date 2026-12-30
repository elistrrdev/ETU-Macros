cmake_minimum_required(VERSION 3.25)
project(EtuMacros LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_CXX_FLAGS "/nologo /EHsc")
set(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG")
set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/INCREMENTAL:NO /OPT:REF /OPT:ICF")

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    src/core/*.cpp src/config/*.cpp src/platform/*.cpp src/macros/*.cpp src/update/*.cpp)
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS src/ui/*.cpp src/app/*.cpp)
file(GLOB IMGUI_SOURCES CONFIGURE_DEPENDS third_party/imgui/*.cpp)

function(etu_options target)
    target_include_directories(${target} PRIVATE src)
    target_include_directories(${target} SYSTEM PRIVATE third_party/imgui third_party/windivert)
    target_compile_definitions(${target} PRIVATE
        UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
    target_compile_options(${target} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/W4 /WX /permissive- /utf-8 /fp:precise /guard:cf /Gy /Gw>)
endfunction()

add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui PRIVATE third_party/imgui)
target_compile_options(imgui PRIVATE /utf-8 /guard:cf /Gy /Gw)

add_library(etu-engine STATIC ${ENGINE_SOURCES})
etu_options(etu-engine)
target_precompile_headers(etu-engine PRIVATE src/pch.hpp)

add_executable(ETU-Macros WIN32 ${APP_SOURCES} resources/etu.rc)
etu_options(ETU-Macros)
target_precompile_headers(ETU-Macros PRIVATE src/pch.hpp)
target_link_libraries(ETU-Macros PRIVATE
    etu-engine imgui advapi32 bcrypt dwmapi gdi32 imm32 iphlpapi ole32 opengl32 shell32 user32 winhttp winmm ws2_32)
target_link_options(ETU-Macros PRIVATE /MANIFEST:NO /GUARD:CF)
set_property(SOURCE resources/etu.rc PROPERTY OBJECT_DEPENDS
    "${CMAKE_SOURCE_DIR}/resources/etu.manifest;${CMAKE_SOURCE_DIR}/resources/notices.txt;${CMAKE_SOURCE_DIR}/LICENSE;${CMAKE_SOURCE_DIR}/third_party/windivert/LICENSE.txt;${CMAKE_SOURCE_DIR}/assets/logo.ico;${CMAKE_SOURCE_DIR}/third_party/windivert/WinDivert.dll;${CMAKE_SOURCE_DIR}/third_party/windivert/WinDivert64.sys")