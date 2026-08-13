cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (NOT DEFINED CMAKE_SYSTEM_NAME OR "${CMAKE_SYSTEM_NAME}" STREQUAL "Android")
    set(CMAKE_SYSTEM_NAME "Linux" CACHE STRING "Host platform" FORCE)
endif()

add_compile_definitions(__ANDROID__=1 ANDROID=1)
add_compile_options(-D__ANDROID__=1 -DANDROID=1)

if(ANDROID OR "${CMAKE_SYSTEM_NAME}" STREQUAL "Android")
    set(CMAKE_CXX_VISIBILITY_PRESET default)
else()
    set(CMAKE_CXX_VISIBILITY_PRESET hidden)
endif()

if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

project(TermuxModMenu VERSION 1.3.0)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK!\n  export GEODE_SDK=$HOME/geode-sdk")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

set(GEODE_TARGET_PLATFORM "Android64" CACHE STRING "Target platform for Geode" FORCE)

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# ============================================
# ImGui support via gd-imgui-cocos
# If this fails to download, build without it:
#   cmake -B build -DNO_IMGUI=1
# ============================================
if (NOT NO_IMGUI)
    # Try to find gd-imgui-cocos in cache first
    if (EXISTS "$ENV{HOME}/.cpm_cache/gd-imgui-cocos")
        message(STATUS "Found cached gd-imgui-cocos")
        add_subdirectory($ENV{HOME}/.cpm_cache/gd-imgui-cocos ${CMAKE_CURRENT_BINARY_DIR}/imgui-cocos)
    else()
        message(STATUS "Fetching gd-imgui-cocos...")
        include(FetchContent)
        FetchContent_Declare(
            imgui-cocos
            GIT_REPOSITORY https://github.com/matcool/gd-imgui-cocos.git
            GIT_TAG        main
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(imgui-cocos)
    endif()
    target_link_libraries(${PROJECT_NAME} imgui-cocos)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAS_IMGUI=1)
    message(STATUS "ImGui support ENABLED")
else()
    message(STATUS "ImGui support DISABLED (NO_IMGUI=1)")
endif()

setup_geode_mod(${PROJECT_NAME})

# Termux fix: strip libraries that don't exist on Android
get_target_property(_LINK_LIBS ${PROJECT_NAME} LINK_LIBRARIES)
if(_LINK_LIBS)
    list(REMOVE_ITEM _LINK_LIBS "stdc++exp" "GLESv2")
    set_target_properties(${PROJECT_NAME} PROPERTIES LINK_LIBRARIES "${_LINK_LIBS}")
endif()
