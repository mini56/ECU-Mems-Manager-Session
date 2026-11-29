cmake_minimum_required(VERSION 3.16)
project(SettingsButtonsOnly LANGUAGES CXX)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
find_package(Qt5 REQUIRED COMPONENTS Widgets)
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
add_executable(settings_buttons_only main.cpp
    "${ROOT}/settingspage.cpp" "${ROOT}/i18n.cpp" "${ROOT}/i18n.h"
    "${ROOT}/qledindicator/qledindicator.cpp" "${ROOT}/qledindicator/qledindicator.h")
target_include_directories(settings_buttons_only PRIVATE "${ROOT}")
target_link_libraries(settings_buttons_only PRIVATE Qt5::Widgets)
if(MSVC)
  target_compile_options(settings_buttons_only PRIVATE /utf-8)
endif()
add_custom_command(TARGET settings_buttons_only POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${ROOT}/translations/fr" "$<TARGET_FILE_DIR:settings_buttons_only>/translations/fr")
