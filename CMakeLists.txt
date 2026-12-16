cmake_minimum_required(VERSION 3.22)
project(kde-wallpaper-slideshow VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Concurrent DBus Gui Qml Quick QuickControls2 Widgets)
find_package(KF6 6.33 REQUIRED COMPONENTS Config CoreAddons DBusAddons GlobalAccel KIO Kirigami Notifications StatusNotifierItem)
find_package(LayerShellQt 6.0 REQUIRED)
find_package(MpvQt 1.0 REQUIRED)
find_package(PNG REQUIRED)
qt_standard_project_setup(REQUIRES 6.8)

# Self-update from the repository's release tags. Packagers turn it off: a
# package manager updates those copies.
option(AUTO_UPDATE "Build the self-updater and its setting" ON)
set(UPDATE_REPOSITORY "https://github.com/doyoungp00/kde-wallpaper-slideshow.git" CACHE STRING "Repository the self-updater follows")
string(REGEX REPLACE "\\.git$" "/releases/download" default_downloads "${UPDATE_REPOSITORY}")
set(UPDATE_DOWNLOADS "${default_downloads}" CACHE STRING "Base URL of the release builds, followed by /vX.Y.Z/<file>")
# On for the builds attached to GitHub releases, which can be unpacked into any prefix.
option(UPDATE_RELEASE_BUILD "Build a release binary rather than a local build" OFF)
if(AUTO_UPDATE)
    # A copy built in a toolbox container is built from source in that container too.
    set(UPDATE_TOOLBOX "")
    if(NOT UPDATE_RELEASE_BUILD AND EXISTS /run/.toolboxenv AND EXISTS /run/.containerenv)
        file(STRINGS /run/.containerenv toolbox_name REGEX "^name=")
        string(REGEX REPLACE "^name=\"(.*)\"$" "\\1" UPDATE_TOOLBOX "${toolbox_name}")
    endif()
    if(UPDATE_RELEASE_BUILD)
        set(UPDATE_LOCAL_BUILD false)
    else()
        set(UPDATE_LOCAL_BUILD true)
    endif()
    configure_file(tools/kde-wallpaper-slideshow-update.in kde-wallpaper-slideshow-update @ONLY)
    install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/kde-wallpaper-slideshow-update DESTINATION ${KDE_INSTALL_LIBEXECDIR})
endif()

add_subdirectory(src)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()

install(FILES io.github.kde-wallpaper-slideshow.desktop DESTINATION ${KDE_INSTALL_APPDIR})

