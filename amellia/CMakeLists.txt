cmake_minimum_required(VERSION 3.21)

project(Amellia VERSION 1.0.0)

# ====== Source files ======
add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/Amellia.cpp
    src/AmelliaUI.cpp
)

# C++20 (Geode v6 supports up to C++23; 20 is a safe default)
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_20)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/include
)

# ====== Geode SDK ======
# The SDK directory must be provided via the GEODE_SDK environment variable
# (set by `geode sdk install`) or as a CMake variable. The Geode CLI handles
# this automatically when you run `geode build`.
if (NOT DEFINED GEODE_SDK AND NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR
        "Geode SDK not found! Set the GEODE_SDK environment variable to point to the SDK,\n"
        "or build with the Geode CLI:  geode build\n"
        "See https://docs.geode-sdk.org/getting-started/sdk/"
    )
endif()

if (DEFINED ENV{GEODE_SDK} AND NOT DEFINED GEODE_SDK)
    set(GEODE_SDK $ENV{GEODE_SDK})
endif()

# Add the SDK and let setup_geode_mod handle linking + .geode packaging
add_subdirectory(${GEODE_SDK} geode)
setup_geode_mod(${PROJECT_NAME})
