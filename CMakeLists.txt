cmake_minimum_required(VERSION 3.15)

################################################################################
##                             D E V I C E   U I                               #
################################################################################
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/version.txt ver)
project(device_ui VERSION ${ver} HOMEPAGE_URL https://github.com/meshtastic/device-ui LANGUAGES C CXX)

message(STATUS "device-ui version: ${PROJECT_VERSION}")

set(MAIN_PROJECT OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(MAIN_PROJECT ON)
endif()

option(ENABLE_DOCTESTS "Include tests in the library. Setting this to OFF will remove all doctest related code.
                        Tests in tests/*.cpp will still be enabled." ${MAIN_PROJECT})
option(ENABLE_DEBUG_LOG "Enable debug log" OFF)
option(MUI_BT_READONLY "View-only screen while a phone owns the node over Bluetooth" ${ENABLE_DOCTESTS})
option(MUI_RUNTIME_ROTATION "Link both perpendicular UI layouts and select the screen rotation at runtime" OFF)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set(CMAKE_FIND_PACKAGE_TARGETS_GLOBAL ON) # with newer cmake versions put all find_package in global scope
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
if(NOT VIEW)
    set(VIEW "ui_320x240")
endif()
set(GENERATED_VIEW ${VIEW})

message(STATUS "Using C++${CMAKE_CXX_STANDARD}")
message(STATUS "Using Generated View: " ${GENERATED_VIEW})

add_compile_definitions(ARCH_PORTDUINO)
add_compile_definitions(ARDUINO)
string(REGEX REPLACE "^ui_" "VIEW_" GENERATED_VIEW_MACRO ${GENERATED_VIEW})
add_compile_definitions(${GENERATED_VIEW_MACRO})
add_compile_definitions(USE_X11=1)

include(FetchContent)
include(Portduino)
include(LovyanGFX)
include(LVGL)
include(protobuf)
include(nanopb)
include(PNGdec)
include(Doctest)

find_package(CURL REQUIRED)

file(GLOB_RECURSE sources      source/* generated/* portduino/* locale/* generated/${GENERATED_VIEW}/*)
file(GLOB_RECURSE sources_test tests/*.cpp)

if(MUI_RUNTIME_ROTATION)
    include(MuiRuntimeRotation)
    mui_runtime_rotation_sources(sources)
endif()

add_library(DeviceUI ${sources})
target_link_libraries(DeviceUI PRIVATE lvgl::lvgl LovyanGFX Portduino Protobufs CURL::libcurl)

if(MUI_RUNTIME_ROTATION)
    mui_runtime_rotation_configure(DeviceUI)
endif()

# Handle Windows Static linking dependencies if applicable
if(WIN32)
    target_compile_definitions(DeviceUI PRIVATE CURL_STATICLIB)
    target_link_libraries(DeviceUI PRIVATE ws2_32 crypt32 wldap32 normaliz)
endif()

if(MUI_BT_READONLY)
    target_compile_definitions(DeviceUI PUBLIC MUI_BT_READONLY=1)
endif()

target_compile_options(DeviceUI PUBLIC -Wall -Wno-format -Wfloat-conversion)

target_include_directories(DeviceUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(DeviceUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(DeviceUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/locale)
target_include_directories(DeviceUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/portduino)
target_include_directories(DeviceUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/generated/${GENERATED_VIEW})
target_include_directories(DeviceUI PRIVATE ${GENERATED_FILES_DIR} ${CMAKE_CURRENT_BINARY_DIR} ${nanopb_SOURCE_DIR})

if(ENABLE_DOCTESTS)
    target_include_directories(DeviceUI PRIVATE ${doctest_SOURCE_DIR})
    target_compile_definitions(DeviceUI PRIVATE UNIT_TEST)
    if(ENABLE_DEBUG_LOG)
        target_compile_definitions(DeviceUI PRIVATE DEBUG_UNIT_TEST)
    endif()
endif()

#
# Unit Tests
#
if(ENABLE_DOCTESTS)
    include(CTest)
    enable_testing()
    # src/ is outside the library's sources, but the protobuf helpers there are needed to link
    # The Portduino target has no file system, which ViewController needs
    file(GLOB sources_portduino_fs ${portduino_SOURCE_DIR}/cores/portduino/FS/*.cpp ${portduino_SOURCE_DIR}/cores/portduino/logging.cpp)
    add_executable(tests ${sources_test} src/mesh-pb-constants.cpp ${sources_portduino_fs})
    target_link_libraries(tests PRIVATE DeviceUI doctest::doctest lvgl::lvgl LovyanGFX Portduino Protobufs
                                        protobuf-nanopb-static)
    if(UNIX AND NOT APPLE)
        # the view base class brings the libinput driver with it
        target_link_libraries(tests PRIVATE input xkbcommon)
    endif()
    target_include_directories(tests PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/locale
        ${CMAKE_CURRENT_SOURCE_DIR}/portduino
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/${GENERATED_VIEW}
        ${GENERATED_FILES_DIR}
        ${CMAKE_CURRENT_BINARY_DIR}
        ${nanopb_SOURCE_DIR}
    )
    set_target_properties(tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    add_test(NAME tests COMMAND tests)

    if(MUI_RUNTIME_ROTATION)
        target_include_directories(tests PRIVATE ${MUI_GLUE_DIR})
        add_test(NAME dual_ui_glue
                 COMMAND ${Python_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_dual_ui.py
                         --check ${MUI_PRIMARY_VIEW})
    endif()
endif()