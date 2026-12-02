cmake_minimum_required(VERSION 3.20)

project(kwin-effect-paintingdrop VERSION 1.0.0 LANGUAGES CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Painting Drop currently supports Linux (KDE Plasma 6 / KWin) only.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

set(QT_MAJOR_VERSION 6)
find_package(ECM REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(FeatureSummary)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus)
find_package(KF6 REQUIRED COMPONENTS CoreAddons Config KCMUtils)
find_package(KWin 6.0 REQUIRED)

# Auto-detect Qt 6 plugin directory across distros (Arch, Fedora, Debian/Ubuntu, openSUSE)
find_program(QTPATHS6_EXECUTABLE
    NAMES qtpaths6 qtpaths-qt6 qtpaths
    HINTS /usr/lib/qt6/bin /usr/lib64/qt6/bin
)
if(QTPATHS6_EXECUTABLE)
    execute_process(
        COMMAND "${QTPATHS6_EXECUTABLE}" --plugin-dir
        OUTPUT_VARIABLE PAINTINGDROP_QT_PLUGIN_DIR
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE QTPATHS_RESULT
    )
    if(QTPATHS_RESULT EQUAL 0 AND IS_ABSOLUTE "${PAINTINGDROP_QT_PLUGIN_DIR}")
        set(KDE_INSTALL_PLUGINDIR "${PAINTINGDROP_QT_PLUGIN_DIR}" CACHE PATH
            "Qt 6 plugin directory used by KWin" FORCE)
    endif()
endif()

add_subdirectory(src)

message(STATUS "Painting Drop version: ${PROJECT_VERSION}")
message(STATUS "Install plugin dir: ${KDE_INSTALL_PLUGINDIR}")
feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
