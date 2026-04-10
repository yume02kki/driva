cmake_minimum_required(VERSION 3.15)
project(driver_vive_x_offset CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT WIN32)
    message(FATAL_ERROR
        "This driver hooks vrserver via MinHook, which is Windows-only. "
        "Build on Windows with MSVC.")
endif()

# ---- OpenVR SDK headers ----------------------------------------------------
set(OPENVR_DIR "" CACHE PATH "Path to the OpenVR SDK root (clone of github.com/ValveSoftware/openvr)")
if(NOT OPENVR_DIR)
    message(FATAL_ERROR "Configure with -DOPENVR_DIR=<path to openvr sdk root>")
endif()

# ---- MinHook (fetched automatically) --------------------------------------
include(FetchContent)
FetchContent_Declare(
    minhook
    GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(minhook)

# ---- Driver DLL ------------------------------------------------------------
add_library(driver_vive_x_offset SHARED
    driver/src/driver_main.cpp
    driver/src/server_provider.cpp
    driver/src/hooking.cpp
    driver/src/hook_injector.cpp
)

target_include_directories(driver_vive_x_offset PRIVATE
    "${OPENVR_DIR}/headers"
    driver/src
)

target_link_libraries(driver_vive_x_offset PRIVATE minhook)

# SteamVR loads this as `driver_<name>.dll` exactly.
set_target_properties(driver_vive_x_offset PROPERTIES
    PREFIX ""
    OUTPUT_NAME "driver_vive_x_offset"
)

if(MSVC)
    target_compile_definitions(driver_vive_x_offset PRIVATE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
endif()
