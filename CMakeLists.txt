cmake_minimum_required(VERSION 3.28)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL" CACHE STRING "")
# Release builds need line info in the PDB for crash logs.
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT ProgramDatabase)

set(ENABLE_SKYRIM_SE ON CACHE BOOL "Build for Skyrim SE" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "Build for Skyrim AE" FORCE)
set(ENABLE_SKYRIM_VR ON CACHE BOOL "Build for Skyrim VR" FORCE)
set(SKSE_SUPPORT_XBYAK ON CACHE BOOL "Enable Xbyak trampoline support" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "Build CommonLibSSE tests" FORCE)

# semantic-release matches this exact line; renaming it breaks releases.
set(VERSION 1.1.1)

project(
  DragonWar
  VERSION ${VERSION}
  DESCRIPTION "DLL for Dragon War - A Dragon Overhaul"
  LANGUAGES CXX
)
set(PROJECT_FRIENDLY_NAME "Dragon War")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(COMMONLIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibVR")
if(NOT EXISTS "${COMMONLIB_PATH}/include/RE/Skyrim.h")
  message(FATAL_ERROR "CommonLibVR is missing. Run: git submodule update --init --recursive")
endif()

find_path(SIMPLEINI_INCLUDE_DIRS "SimpleIni.h" REQUIRED)
find_path(CLIBUTIL_INCLUDE_DIRS "ClibUtil/rng.hpp" REQUIRED)

add_subdirectory("${COMMONLIB_PATH}" CommonLibSSE EXCLUDE_FROM_ALL)
include("${COMMONLIB_PATH}/cmake/CommonLibSSE.cmake")

configure_file(cmake/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)

file(GLOB_RECURSE headers CONFIGURE_DEPENDS include/*.h)
file(GLOB_RECURSE sources CONFIGURE_DEPENDS src/*.cpp)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${headers} ${sources})

add_commonlibsse_plugin(
  ${PROJECT_NAME}
  AUTHOR "colinswrath and ThirdEyeSqueegee"
  USE_ADDRESS_LIBRARY
  SOURCES ${headers} ${sources} "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
)

target_compile_definitions(${PROJECT_NAME} PRIVATE _UNICODE UNICODE NOMINMAX)

target_include_directories(
  ${PROJECT_NAME}
  PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${SIMPLEINI_INCLUDE_DIRS}"
  "${CLIBUTIL_INCLUDE_DIRS}"
)

target_precompile_headers(${PROJECT_NAME} PRIVATE include/PCH.h)

target_compile_options(${PROJECT_NAME} PRIVATE /EHsc /MP /W4 /utf-8 /permissive- /Zc:preprocessor)
target_link_options(
  ${PROJECT_NAME}
  PRIVATE
  /DEBUG:FULL
  "$<$<CONFIG:Release>:/INCREMENTAL:NO;/OPT:REF;/OPT:ICF>"
)

include(FetchContent)
FetchContent_Declare(EmbedLicenses GIT_REPOSITORY https://github.com/alandtse/embed-licenses.git GIT_TAG v0.2.0)
FetchContent_MakeAvailable(EmbedLicenses)
target_embed_licenses(${PROJECT_NAME} BUNDLED "${COMMONLIB_PATH}" "${COMMONLIB_PATH}/extern/openvr")
