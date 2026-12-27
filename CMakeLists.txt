cmake_minimum_required(VERSION 3.16)

project(SanAutosave LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "SanAutosave targets Windows (32-bit x86).")
endif()

# Enforce 32-bit x86 (Win32) since gta_sa.exe is a 32-bit process
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "SanAutosave must be built as 32-bit (Win32). Reconfigure with: cmake -B build -A Win32")
endif()

add_library(SanAutosave SHARED src/dllmain.cpp)

set_target_properties(SanAutosave PROPERTIES
    PREFIX ""
    SUFFIX ".asi"
    OUTPUT_NAME "SanAutosave"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/dist"
)

target_include_directories(SanAutosave PRIVATE src)

target_compile_definitions(SanAutosave PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
)

target_link_libraries(SanAutosave PRIVATE user32)

if(MSVC)
    target_compile_options(SanAutosave PRIVATE
        /W3
        /EHsc
        $<$<CONFIG:Release>:/O2>
    )
endif()
