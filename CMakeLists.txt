cmake_minimum_required(VERSION 3.20)
set(TARGET xscene)
if(NOT CMAKE_TOOLCHAIN_FILE AND NOT DEFINED CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER clang++)
endif()
project(${TARGET} VERSION 1.1.0 LANGUAGES CXX)

# =========================
# Options
# =========================
option(XSCENE_STABLE_RELEASE "Channel as stable release" OFF)
option(BUILD_TESTS "Build unit tests" OFF)
option(XSCENE_GUI "Build the window and the tray icon (Qt 6.5)" ON)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY) # -D to build out of the source tree
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
endif()
add_compile_definitions(XSCENE_VERSION="${PROJECT_VERSION}")

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
set(X_COMPONENTS app term desktop)
if(XSCENE_GUI)
    list(APPEND X_COMPONENTS ui) # Qt theme, widgets and tray
endif()
if(BUILD_TESTS)
    list(APPEND X_COMPONENTS testkit testkit_desktop testkit_term) # fakes of the tests
endif()
find_package(libx 0.8.1 CONFIG REQUIRED COMPONENTS ${X_COMPONENTS}) # Shared parts of the x applications

# Ccache
find_program(CCACHE_PROGRAM ccache)
if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)

# =========================
# Sources
# =========================
set(SRC
    # Entry
    src/xscene/app/main.cpp
)

set(SRC_SHARED
    ## Core (sub-part: scene)
    src/xscene/core/scene/SceneParser.cpp
    src/xscene/core/scene/SceneStore.cpp
    src/xscene/core/scene/describe.cpp
    src/xscene/core/scene/folders.cpp
    src/xscene/core/scene/Trust.cpp

    ## Core (sub-part: terminal)
    src/xscene/core/terminal/drivers.cpp
    src/xscene/core/terminal/Opener.cpp
    src/xscene/core/terminal/tmux.cpp

    ## Core (sub-part: app)
    src/xscene/core/app/DesktopEntry.cpp
    src/xscene/core/app/AppCatalog.cpp
    src/xscene/core/app/matcher.cpp
    src/xscene/core/app/resolve.cpp

    ## Core (sub-part: apply)
    src/xscene/core/apply/Loader.cpp
    src/xscene/core/apply/Protected.cpp
    src/xscene/core/apply/Snapshot.cpp
    src/xscene/core/apply/Closer.cpp
    src/xscene/core/apply/Record.cpp
    src/xscene/core/apply/Session.cpp

    ## Core (sub-part: macro)
    src/xscene/core/macro/Step.cpp
    src/xscene/core/macro/Player.cpp
    src/xscene/core/macro/Recorder.cpp
    src/xscene/core/macro/GlobalRecording.cpp

    ## Core (sub-part: startup)
    src/xscene/core/startup/XdgStartup.cpp
    src/xscene/core/startup/WindowsStartup.cpp

    ## Core (sub-part: settings)
    src/xscene/core/settings/Settings.cpp

    ## Core (sub-part: manage)
    src/xscene/core/manage/Manager.cpp
    src/xscene/core/manage/editor.cpp

    ## Platform
    src/xscene/platform/DesktopAdapter.cpp
    src/xscene/platform/SystemLauncher.cpp
    src/xscene/platform/KeyboardAdapter.cpp
    src/xscene/platform/CaptureAdapter.cpp
)

# The front-ends and the program that composes them
set(SRC_FRONT
    ## App
    src/xscene/app/Xscene.cpp

    ## Ui (sub-part: cli)
    src/xscene/ui/cli/request.cpp
    src/xscene/ui/cli/Cli.cpp

    ## Ui (sub-part: tty)
    src/xscene/ui/tty/texts.cpp
    src/xscene/ui/tty/Tty.cpp
    src/xscene/ui/tty/record.cpp
)

# Ui (sub-part: gui)
if(XSCENE_GUI)
    list(APPEND SRC_FRONT
        src/xscene/ui/gui/texts.cpp
        src/xscene/ui/gui/review.cpp
        src/xscene/ui/gui/MainWindow.cpp
        src/xscene/ui/gui/ClosingDialog.cpp
        src/xscene/ui/gui/LoginDialog.cpp
        src/xscene/ui/gui/RecordDialog.cpp
        src/xscene/ui/gui/run.cpp
    )
endif()

# Platform (sub-part: what each system does its own way)
if(WIN32)
    list(APPEND SRC_SHARED
        src/xscene/platform/windows/SystemProcesses.cpp
        src/xscene/platform/windows/line_state.cpp
    )
else()
    list(APPEND SRC_SHARED
        src/xscene/platform/linux/SystemProcesses.cpp
        src/xscene/platform/linux/line_state.cpp
    )
endif()

add_library(${TARGET}_core STATIC ${SRC_SHARED})
add_library(${TARGET}_front STATIC ${SRC_FRONT})
add_executable(${TARGET} ${SRC})
if(WIN32)
    enable_language(RC)
    configure_file(cmake/windows/xscene.rc.in xscene.rc @ONLY) # icon, manifest (UTF-8), version
    target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/xscene.rc)
endif()

# =========================
# Special Targets
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Release (build ...)
# =========================
add_custom_target(release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET}
    VERBATIM
)

# =========================
# Dependencies
# =========================
target_include_directories(${TARGET}_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(${TARGET}_core PUBLIC
    utils::utils
    x::app
    x::term
    x::desktop
)
target_link_libraries(${TARGET}_front PUBLIC ${TARGET}_core)
if(XSCENE_GUI)
    target_link_libraries(${TARGET}_front PUBLIC x::ui)
    target_compile_definitions(${TARGET}_front PUBLIC XSCENE_GUI)
endif()
target_link_libraries(${TARGET} PRIVATE ${TARGET}_front)
if(MINGW)
    target_link_options(${TARGET} PRIVATE -static-libgcc -static-libstdc++) # Qt stays in its dll, shipped next to the .exe
endif()

# =========================
# Modes
# =========================
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_build_types(${TARGET}_core)
x_build_types(${TARGET}_front)
x_build_types(${TARGET})

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})
if(UNIX AND NOT APPLE)
    # GNOME Shell side of the windows (enabled by the user)
    install(DIRECTORY ${CMAKE_SOURCE_DIR}/extension/xscene@tsukini22.github.io DESTINATION ${CMAKE_INSTALL_DATADIR}/gnome-shell/extensions)
    if(XSCENE_GUI)
        install(FILES ${CMAKE_SOURCE_DIR}/assets/xscene.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
        install(FILES ${CMAKE_SOURCE_DIR}/assets/xscene.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    endif()
endif()

# =========================
# Utils
# =========================
add_custom_target(get_unregistered_files
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/scripts/unregistered.cmake
    COMMENT "Sources of src/ and tests/ missing from the CMake lists"
    VERBATIM
)

# =========================
# Package Building
# =========================
# What the package workflow of the CI builds
add_custom_target(package_release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target package --parallel
    VERBATIM
)

include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL https://github.com/TsukiNi22/xscene
    STABLE ${XSCENE_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
set(LOADED_AT_RUN_TIME "")
if(NOT WIN32)
    set(LOADED_AT_RUN_TIME RPM libXtst DEB libxtst6 ARCH libxtst) # macros on X11: no package tool sees it
endif()
x_package(NAME ${TARGET} SUMMARY "Saves a working setup of terminals, apps and windows and brings it back" ${LOADED_AT_RUN_TIME})
x_packaging_end()
