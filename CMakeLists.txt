cmake_minimum_required(VERSION 3.16)

project(mini5cfg VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(hidapi CONFIG REQUIRED)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
    src/main.cpp
    src/main_window.cpp
    src/main_window.h
    src/main_window.ui
    src/connect_dialog.cpp
    src/connect_dialog.h
    src/connect_dialog.ui
    src/calibrate_wizard.cpp
    src/calibrate_wizard.h
    src/calibrate_wizard.ui
    src/reconnect_dialog.h
    src/reconnect_dialog.cpp
    src/reconnect_dialog.ui
    src/actuation_dialog.h
    src/actuation_dialog.cpp
    src/actuation_dialog.ui
    src/controller_widget.h
    src/controller_widget.cpp
    src/command/reset.cpp
    src/command/version.cpp
    src/command/calibrate.cpp
    src/hid_context.cpp
)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

if (${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(mini5cfg MANUAL_FINALIZATION ${PROJECT_SOURCES})
else()
    add_executable(mini5cfg ${PROJECT_SOURCES})
endif()

target_link_libraries(mini5cfg PRIVATE
    hidapi::hidapi
    Qt${QT_VERSION_MAJOR}::Widgets
)

if (${QT_VERSION} VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER net.aixxe.mini5cfg)
endif()

set_target_properties(mini5cfg PROPERTIES ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION
        ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING
        ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE
        TRUE
    WIN32_EXECUTABLE
        TRUE
)

include(GNUInstallDirs)

install(TARGETS mini5cfg
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if (QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(mini5cfg)
endif()
