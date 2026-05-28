cmake_minimum_required(VERSION 3.22)
project(DynLights CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# --- Required flags (per Levi Launchroid spec) ---
add_compile_options(
    -O2
    -fPIC
    -fvisibility=hidden
    -fvisibility-inlines-hidden
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wno-unused-function
    -Wno-unused-parameter
)
add_link_options(
    -Wl,--gc-sections
    -Wl,--exclude-libs,ALL
    -Wl,-z,max-page-size=16384
)

# --- Dobby (inline hooking) ---
set(DOBBY_DIR ${CMAKE_SOURCE_DIR}/external/dobby)
if(NOT EXISTS ${DOBBY_DIR}/CMakeLists.txt)
    message(FATAL_ERROR "Dobby not found at ${DOBBY_DIR}. Run ./build.sh which fetches it.")
endif()

set(DOBBY_DEBUG OFF CACHE BOOL "" FORCE)
set(DOBBY_GENERATE_SHARED OFF CACHE BOOL "" FORCE)
add_subdirectory(${DOBBY_DIR} ${CMAKE_BINARY_DIR}/dobby_build EXCLUDE_FROM_ALL)

# --- Sources ---
set(LDL_SOURCES
    src/main.cpp
    src/exports.cpp
    src/DynamicLight.cpp
    src/HookManager.cpp
    src/BedrockSymbols.cpp
)

add_library(DynLights SHARED ${LDL_SOURCES})

target_include_directories(DynLights PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include
    ${DOBBY_DIR}/include
)

target_link_libraries(DynLights PRIVATE
    dobby
    log
    android
    dl
    EGL
    GLESv3
)

set_target_properties(DynLights PROPERTIES
    OUTPUT_NAME "DynLights"      # produces libDynLights.so
    PREFIX "lib"
    SUFFIX ".so"
)

# Emit final artifact at build/libDynLights.so
add_custom_command(TARGET DynLights POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE:DynLights>
        ${CMAKE_SOURCE_DIR}/build/libDynLights.so
    COMMENT "📦 Copied libDynLights.so to build/"
)
