cmake_minimum_required(VERSION 3.20)
if(CMAKE_HOST_APPLE AND NOT CMAKE_SYSTEM_NAME AND NOT CMAKE_TOOLCHAIN_FILE
        AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET AND "$ENV{MACOSX_DEPLOYMENT_TARGET}" STREQUAL "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS deployment target")
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(example_qrcode VERSION 0.1.1 LANGUAGES NONE)
    include("${CMAKE_CURRENT_SOURCE_DIR}/HuxerUIProject.cmake")
    set(HUXERUI_QRCODE_BUILD_VIEW ON CACHE BOOL "" FORCE)
    set(HUXERUI_QRCODE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../.." "${CMAKE_BINARY_DIR}/lib-qrcode")
endif()

set(_preview_sources src/app.cpp src/application.cpp)
if(WIN32)
    file(GLOB APP_PLATFORM_SOURCE_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/windows/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/windows/*.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/windows/*.cxx")
    list(APPEND _preview_sources ${APP_PLATFORM_SOURCE_FILES})
elseif(APPLE AND NOT IOS)
    file(GLOB APP_PLATFORM_SOURCE_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/macos/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/macos/*.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/macos/*.cxx")
    list(APPEND _preview_sources ${APP_PLATFORM_SOURCE_FILES})
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    file(GLOB APP_PLATFORM_SOURCE_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/linux/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/linux/*.cc"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/linux/*.cxx")
    list(APPEND _preview_sources ${APP_PLATFORM_SOURCE_FILES})
endif()

huxerui_add_app(example_qrcode
    SOURCES ${_preview_sources}
    BUNDLE_NAME "Lib-QRCode Preview"
    BUNDLE_IDENTIFIER "org.huxerui.lib.qrcode.preview")
huxerui_add_resources(example_qrcode
    ROOT resources
    NAMESPACE qrcode_preview)
if(COMMAND huxerui_configure_project_app)
    huxerui_configure_project_app(example_qrcode)
endif()
huxerui_use_library(example_qrcode TARGET HuxerUI::QRCode)
if(NOT HUXERUI_LIBRARY_GRAPH_ONLY)
    target_compile_options(example_qrcode PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8;/W4;/permissive->")
    option(QRCODE_PREVIEW_MOBILE_SMOKE "Check the bundled reference image on first preview composition" OFF)
    if(QRCODE_PREVIEW_MOBILE_SMOKE)
        target_compile_definitions(example_qrcode PRIVATE QRCODE_PREVIEW_MOBILE_SMOKE=1)
    endif()
endif()
