set(TARGET unit_tests)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}) # TARGET destination

# =========================
# Requirement
# =========================
if(CMAKE_CROSSCOMPILING)
    find_package(GTest CONFIG QUIET) # built for the target in the sysroot
endif()
if(CMAKE_CROSSCOMPILING AND NOT GTest_FOUND)
    # No GTest package for the target (ex: MinGW): built from the sources
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
elseif(NOT CMAKE_CROSSCOMPILING)
    find_package(GTest REQUIRED)
endif()

# =========================
# Sources
# =========================
# Explicit list: get_unregistered_files reports what is missing
set(SRC
    ## Core (sub-part: scene)
    xscene/core/scene/SceneParser.cpp
    xscene/core/scene/SceneStore.cpp
    xscene/core/scene/describe.cpp
    xscene/core/scene/folders.cpp
    xscene/core/scene/Trust.cpp

    ## Core (sub-part: terminal)
    xscene/core/terminal/drivers.cpp
    xscene/core/terminal/Opener.cpp
    xscene/core/terminal/tmux.cpp

    ## Core (sub-part: app)
    xscene/core/app/DesktopEntry.cpp
    xscene/core/app/AppCatalog.cpp
    xscene/core/app/matcher.cpp
    xscene/core/app/resolve.cpp

    ## Core (sub-part: apply)
    xscene/core/apply/Loader.cpp
    xscene/core/apply/Protected.cpp
    xscene/core/apply/Closer.cpp
    xscene/core/apply/Record.cpp
    xscene/core/apply/Session.cpp
    xscene/core/apply/Snapshot.cpp

    ## Core (sub-part: macro)
    xscene/core/macro/Step.cpp
    xscene/core/macro/Player.cpp
    xscene/core/macro/Recorder.cpp
    xscene/core/macro/GlobalRecording.cpp

    ## Core (sub-part: startup)
    xscene/core/startup/XdgStartup.cpp
    xscene/core/startup/WindowsStartup.cpp

    ## Core (sub-part: settings)
    xscene/core/settings/Settings.cpp

    ## Core (sub-part: manage)
    xscene/core/manage/Manager.cpp
    xscene/core/manage/editor.cpp

    ## Platform
    xscene/platform/DesktopAdapter.cpp

    ## Ui (sub-part: cli)
    xscene/ui/cli/request.cpp
    xscene/ui/cli/Cli.cpp

    ## Ui (sub-part: tty)
    xscene/ui/tty/Tty.cpp
    xscene/ui/tty/record.cpp
)

# Ui (sub-part: gui)
if(XSCENE_GUI)
    list(APPEND SRC
        fakes/Application.cpp
        xscene/ui/gui/texts.cpp
        xscene/ui/gui/MainWindow.cpp
        xscene/ui/gui/ClosingDialog.cpp
        xscene/ui/gui/LoginDialog.cpp
        xscene/ui/gui/lsan.cpp
        xscene/ui/gui/RecordDialog.cpp
        xscene/ui/gui/shots.cpp
    )
endif()

add_executable(${TARGET} ${SRC})
target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(${TARGET} PRIVATE
    ${PROJECT_NAME}_front
    x::testkit
    x::testkit_desktop
    x::testkit_term
    GTest::gtest
    GTest::gtest_main
)
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_build_types(${TARGET})
target_compile_options(${TARGET} PRIVATE -g -ggdb3)

include(GoogleTest)
if(CMAKE_CROSSCOMPILING)
    gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 120) # run under the emulator
else()
    gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST)
endif()
