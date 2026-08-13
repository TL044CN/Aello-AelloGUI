cmake_minimum_required(VERSION 3.16)

include(CMakeFiles/version.cmake)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(Aello_GUI
    VERSION ${PROJECT_VERSION}
    DESCRIPTION "Aello_GUI - Retained-mode GUI addon for the Aello engine"
    LANGUAGES CXX
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

include(CMakeFiles/doxygen.cmake)

add_doxygen_input(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/Aello_GUI/"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/mainpage.dox"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/guides.dox"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/guide_widgets.dox"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/guide_layout.dox"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/guide_controls.dox"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/guide_input.dox"
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/guide_buildsystem.dox"
)

# Defines aello_gui_add_shaders(<target>) - a consuming app calls this itself (see the
# function's own doc comment in CMakeFiles/shaders.cmake for why this can't just be
# compiled as part of building this library).
include(CMakeFiles/shaders.cmake)

# When add_subdirectory()'d after submodules/Aello (as Aello_Example does), the
# Aello::Engine target already exists and this is a no-op. When Aello_GUI is
# configured on its own (e.g. to `cmake --install` it standalone), fall back to
# find_package() so it can still locate an installed Aello.
if(NOT TARGET Aello::Engine)
    find_package(Aello CONFIG QUIET)
endif()

if(NOT TARGET Aello::Engine)
    message(FATAL_ERROR "Aello_GUI requires the Aello::Engine target - either "
                         "add_subdirectory(submodules/Aello) before add_subdirectory(submodules/Aello_GUI), "
                         "or install Aello and point CMAKE_PREFIX_PATH at it so find_package(Aello) can find it")
endif()

file(GLOB_RECURSE ${PROJECT_NAME}_SOURCE source/*.cpp)

add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_SOURCE})
target_include_directories(${PROJECT_NAME} PRIVATE include/Aello_GUI)
target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    Aello::Engine
)

set(AELLO_GUI_LOCAL_RPATH_ORIGIN "$ORIGIN")
if(APPLE)
    set(AELLO_GUI_LOCAL_RPATH_ORIGIN "@loader_path")
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/lib
    LIBRARY_OUTPUT_NAME ${PROJECT_NAME}
    EXPORT_NAME GUI
    BUILD_RPATH "${AELLO_GUI_LOCAL_RPATH_ORIGIN}"
    INSTALL_RPATH "${AELLO_GUI_LOCAL_RPATH_ORIGIN}"
)

add_library(Aello::GUI ALIAS ${PROJECT_NAME})

# Contribute to the Aello::Aello umbrella target if it's around (it is,
# whenever submodules/Aello has been add_subdirectory()'d first, which is
# already required above) - see the matching comment in Aello's own
# CMakeLists.txt.
if(TARGET AelloUmbrella)
    target_link_libraries(AelloUmbrella INTERFACE Aello::GUI)
endif()

install(TARGETS ${PROJECT_NAME}
    EXPORT Aello_GUITargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# The exported Aello_GUITargets.cmake/Aello_GUIConfig.cmake (find_package() support) can only
# be generated when Aello::Engine itself came from an already-installed, find_package()-able
# Aello package above - CMake's install(EXPORT ...) refuses to export a target whose PUBLIC
# link interface points at an in-tree (non-imported) build target that isn't itself part of
# any export set. When Aello_GUI is instead being built alongside an in-tree Aello - its own
# submodules/Aello fallback, or a combining parent workspace's add_subdirectory(AelloEngine) -
# skip Config generation: there is no complete package to find_package() in that scenario
# anyway, since the in-tree Aello isn't installed either. The plain library/headers above are
# still installed either way.
if(NOT TARGET Aello)
    install(EXPORT Aello_GUITargets
        FILE Aello_GUITargets.cmake
        NAMESPACE Aello::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Aello_GUI
    )

    # aello_gui_add_shaders() (and its bundled chrome shaders/ directory it
    # points at) needs to be available to consumers that reach Aello_GUI via
    # find_package() too, not just add_subdirectory().
    install(FILES CMakeFiles/shaders.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Aello_GUI)
    install(DIRECTORY shaders DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake)

    configure_package_config_file(
        CMakeFiles/Aello_GUIConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_GUIConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Aello_GUI
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_GUIConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_GUIConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/Aello_GUIConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Aello_GUI
    )
endif()

finalize_doxygen_input()
