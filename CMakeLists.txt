cmake_minimum_required(VERSION 3.16)

project(Iconizer
        VERSION 0.1.0
        LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep build products in the binary tree; stage only runnable files in dist.
set(CMAKE_INSTALL_BINDIR ".")
set(CMAKE_INSTALL_LIBDIR "lib")
include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS
        Core
        Gui
        Qml
        Quick
        QuickControls2
        Widgets
        Svg
)

qt_standard_project_setup(REQUIRES 6.11)

# ---------------------------------------------------------------------------
# Core application logic & QML module
# ---------------------------------------------------------------------------

qt_add_library(IconizerCore STATIC
        src/models/iconmodel.h              src/models/iconmodel.cpp
        src/models/iconfiltermodel.h        src/models/iconfiltermodel.cpp
        src/services/collectionstore.h      src/services/collectionstore.cpp
        src/services/iconfilepicker.h       src/services/iconfilepicker.cpp
        src/services/appsettings.h          src/services/appsettings.cpp
        src/services/windowscontextmenu.h   src/services/windowscontextmenu.cpp
        src/services/foldericoninstaller.h  src/services/foldericoninstaller.cpp

)

target_link_libraries(IconizerCore
        PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Widgets
        Qt6::Svg
)

if(WIN32)
    target_link_libraries(IconizerCore PUBLIC shell32)
endif()

target_include_directories(IconizerCore PUBLIC
        src
        src/models
)

# ---------------------------------------------------------------------------
# QML UI module
# ---------------------------------------------------------------------------

set_source_files_properties(
        qml/Main.qml
        PROPERTIES QT_RESOURCE_ALIAS "Main.qml"
)

set_source_files_properties(
        qml/components/IconCard.qml
        PROPERTIES QT_RESOURCE_ALIAS "IconCard.qml"
)

set_source_files_properties(
        qml/components/IconGrid.qml
        PROPERTIES QT_RESOURCE_ALIAS "IconGrid.qml"
)

set_source_files_properties(
        qml/views/IconLibrary.qml
        PROPERTIES QT_RESOURCE_ALIAS "IconLibrary.qml"
)

set_source_files_properties(qml/components/LibraryDialog.qml PROPERTIES QT_RESOURCE_ALIAS "LibraryDialog.qml")
set_source_files_properties(qml/components/ActionButton.qml PROPERTIES QT_RESOURCE_ALIAS "ActionButton.qml")
set_source_files_properties(qml/components/CollectionTab.qml PROPERTIES QT_RESOURCE_ALIAS "CollectionTab.qml")
file(GLOB UI_ICONS CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "qml/icons/*.svg")
foreach(UI_ICON IN LISTS UI_ICONS)
    get_filename_component(UI_ICON_NAME "${UI_ICON}" NAME)
    set_source_files_properties("${UI_ICON}" PROPERTIES QT_RESOURCE_ALIAS "ui-icons/${UI_ICON_NAME}")
endforeach()

file(GLOB BUILTIN_ICONS CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "assets/*.svg" "assets/*.png" "assets/*.ico" "assets/*.jpg" "assets/*.jpeg" "assets/*.webp" "assets/*.bmp")

qt_add_qml_module(IconizerCore
        URI Iconizer
        VERSION 1.0
        PLUGIN_TARGET IconizerUiplugin

        QML_FILES
        qml/Main.qml
        qml/components/IconCard.qml
        qml/components/LibraryDialog.qml
        qml/components/ActionButton.qml
        qml/components/CollectionTab.qml
        qml/components/IconGrid.qml
        qml/views/IconLibrary.qml

        RESOURCES
        ${BUILTIN_ICONS}
        ${UI_ICONS}
)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------

qt_add_executable(Iconizer
        src/main.cpp
)

target_link_libraries(Iconizer
        PRIVATE
        IconizerCore
        IconizerUiplugin
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
)

if(WIN32)
    set_target_properties(Iconizer PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

set_target_properties(Iconizer PROPERTIES
        INSTALL_RPATH "$ORIGIN/lib"
)
install(TARGETS Iconizer
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT Runtime
        BUNDLE DESTINATION "." COMPONENT Runtime
)
qt_generate_deploy_qml_app_script(
        TARGET Iconizer
        OUTPUT_SCRIPT iconizer_deploy_script
)
install(SCRIPT "${iconizer_deploy_script}" COMPONENT Runtime)

add_custom_target(dist ALL
        COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}"
                --config "$<CONFIG>" --component Runtime
                --prefix "${CMAKE_SOURCE_DIR}/build/dist"
        DEPENDS Iconizer
        COMMENT "Deploying Iconizer and Qt dependencies to build/dist"
        VERBATIM
)
include(CTest)
if(BUILD_TESTING)
    qt_add_executable(IconizerCollectionsTest tests/collections.cpp)
    target_link_libraries(IconizerCollectionsTest PRIVATE IconizerCore)
    add_test(NAME collections COMMAND IconizerCollectionsTest)
    qt_add_executable(IconizerWindowsIntegrationTest tests/windowsintegration.cpp)
    target_link_libraries(IconizerWindowsIntegrationTest PRIVATE IconizerCore)
    add_test(NAME windowsintegration COMMAND IconizerWindowsIntegrationTest)
    set_tests_properties(windowsintegration PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
