# For more information about build system see
# https://docs.espressif.com/projects/esp-idf/en/latest/api-guides/build-system.html
# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
if(NOT IDF_TARGET AND DEFINED ENV{IDF_TARGET})
    set(IDF_TARGET "$ENV{IDF_TARGET}")
endif()
if(IDF_TARGET STREQUAL "esp32p4" OR (NOT IDF_TARGET AND NOT DEFINED ENV{IDF_TARGET}))
    set(EXTRA_COMPONENT_DIRS "peripheral" "components")
else()
    set(EXTRA_COMPONENT_DIRS "peripheral/bsp_extra" "components")
endif()
if(IDF_TARGET STREQUAL "esp32s3" OR "$ENV{IDF_TARGET}" STREQUAL "esp32s3")
    idf_build_set_property(DEPENDENCIES_LOCK "${CMAKE_SOURCE_DIR}/dependencies.crowpanel7.lock")
    set(PROJECT_VER "0.5.1-7port.1")
    project(ScopeBuddy7Port)
else()
    set(PROJECT_VER "0.5.1")
    project(ScopeBuddy)
endif()
