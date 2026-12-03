cmake_minimum_required(VERSION 3.20)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
    endif()
endif()

project(CountdownArena VERSION 1.3.0 LANGUAGES CXX)
set(CDA_VERSION_STRING "1.3.0")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    # Static CRT: the plugin DLL does not depend on a VC++ redistributable.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# ---------------------------------------------------------------------------
# FFGL SDK (Resolume) - pinned commit
# Override with -DFETCHCONTENT_SOURCE_DIR_FFGL=/path/to/ffgl for offline builds.
# ---------------------------------------------------------------------------
include(FetchContent)
set(FFGL_COMMIT 5b6e07840277df9ec35a228b9eb067636316350f)
FetchContent_Declare(ffgl
    URL https://github.com/resolume/ffgl/archive/${FFGL_COMMIT}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_GetProperties(ffgl)
if(NOT ffgl_POPULATED)
    FetchContent_Populate(ffgl)
endif()
set(FFGL_LIB ${ffgl_SOURCE_DIR}/source/lib)

# ---------------------------------------------------------------------------
# Plugin
# ---------------------------------------------------------------------------
set(SOURCES
    src/CountdownArena.cpp
    src/CountdownArena.h
    src/Timer.cpp
    src/Timer.h
    src/FontAtlas.cpp
    src/FontAtlas.h
    src/Platform.cpp
    src/Platform.h
    src/Looks.h
    src/Shaders.h
    src/GLUtil.cpp
    src/GLUtil.h
    src/FallbackFont.h
    src/StbImpl.cpp
    ${FFGL_LIB}/FFGLSDK.cpp
)

add_library(CountdownArena MODULE ${SOURCES})

target_compile_definitions(CountdownArena PRIVATE CDA_VERSION="${CDA_VERSION_STRING}")
target_include_directories(CountdownArena PRIVATE
    ${FFGL_LIB}
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
)

if(WIN32)
    set(GLEW_DIR ${ffgl_SOURCE_DIR}/deps/glew-2.1.0)
    target_include_directories(CountdownArena PRIVATE ${GLEW_DIR}/include)
    target_compile_definitions(CountdownArena PRIVATE GLEW_STATIC NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
    if(MSVC)
        target_link_libraries(CountdownArena PRIVATE ${GLEW_DIR}/lib/Release/x64/glew32s.lib opengl32 advapi32 shell32)
        target_compile_options(CountdownArena PRIVATE /W3 /MP /utf-8)
    else()
        # MinGW (cross) build: compile GLEW from source, link everything statically.
        # Override with -DFETCHCONTENT_SOURCE_DIR_GLEWSRC=/path/to/glew-2.1.0 for offline builds.
        enable_language(C)
        FetchContent_Declare(glewsrc
            URL https://github.com/nigels-com/glew/releases/download/glew-2.1.0/glew-2.1.0.tgz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_GetProperties(glewsrc)
        if(NOT glewsrc_POPULATED)
            FetchContent_Populate(glewsrc)
        endif()
        target_sources(CountdownArena PRIVATE ${glewsrc_SOURCE_DIR}/src/glew.c)
        if(CMAKE_HOST_UNIX)
            # The FFGL SDK includes <Windows.h>; MinGW headers on case-sensitive file systems are lowercase.
            file(WRITE ${CMAKE_BINARY_DIR}/compat/Windows.h "#include <windows.h>\n")
            target_include_directories(CountdownArena PRIVATE ${CMAKE_BINARY_DIR}/compat)
        endif()
        target_link_libraries(CountdownArena PRIVATE opengl32 advapi32 shell32)
        target_link_options(CountdownArena PRIVATE -static -static-libgcc -static-libstdc++ -s)
    endif()
    set_target_properties(CountdownArena PROPERTIES PREFIX "" SUFFIX ".dll")

elseif(APPLE)
    find_library(OPENGL_FRAMEWORK OpenGL REQUIRED)
    find_library(COCOA_FRAMEWORK Cocoa REQUIRED)
    target_link_libraries(CountdownArena PRIVATE ${OPENGL_FRAMEWORK} ${COCOA_FRAMEWORK})
    target_compile_definitions(CountdownArena PRIVATE GL_SILENCE_DEPRECATION)
    set_target_properties(CountdownArena PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION bundle
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in
        MACOSX_BUNDLE_GUI_IDENTIFIER com.tiagoventura.countdownarena
        MACOSX_BUNDLE_BUNDLE_NAME CountdownArena
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    )

else()
    # Linux: only used for compile checks and the offscreen test host; Resolume does not run on Linux.
    find_package(OpenGL REQUIRED)
    find_package(GLEW REQUIRED)
    target_link_libraries(CountdownArena PRIVATE GLEW::GLEW OpenGL::GL ${CMAKE_DL_LIBS})
    set_target_properties(CountdownArena PROPERTIES PREFIX "")
endif()

# ---------------------------------------------------------------------------
# Unit tests for the timer logic (no OpenGL)
# ---------------------------------------------------------------------------
option(CDA_BUILD_TESTS "Build tests and the offscreen FFGL test host" OFF)
if(CDA_BUILD_TESTS)
    add_executable(timer_tests tests/timer_tests.cpp src/Timer.cpp)
    target_include_directories(timer_tests PRIVATE src)
    if(NOT WIN32)
        add_executable(test_host tests/test_host.cpp)
        if(APPLE)
            target_link_libraries(test_host PRIVATE ${OPENGL_FRAMEWORK})
        else()
            find_package(OpenGL REQUIRED COMPONENTS OpenGL EGL)
            target_link_libraries(test_host PRIVATE GLEW::GLEW OpenGL::OpenGL OpenGL::EGL ${CMAKE_DL_LIBS})
        endif()
    endif()
endif()
