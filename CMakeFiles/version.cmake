
find_package(Git QUIET)

if(Git_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} describe --tags --abbrev=0 --match "v*.*.*" HEAD
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_TAG_VERSION
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    if(NOT GIT_TAG_VERSION)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags --abbrev=0 HEAD
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE GIT_TAG_VERSION
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
    endif()

    if(GIT_TAG_VERSION)
        string(REGEX REPLACE "^v" "" CLEAN_VERSION "${GIT_TAG_VERSION}")
        if(CLEAN_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+")
            set(PROJECT_VERSION "${CLEAN_VERSION}")
            message(STATUS "Version determined from Git tag: ${PROJECT_VERSION}")
        else()
            set(PROJECT_VERSION "1.0.0")
            message(STATUS "Git tag '${GIT_TAG_VERSION}' doesn't match version format, using default: ${PROJECT_VERSION}")
        endif()
    else()
        set(PROJECT_VERSION "1.0.0")
        message(STATUS "No Git tags found, using default version: ${PROJECT_VERSION}")
    endif()
else()
    set(PROJECT_VERSION "1.0.0")
    message(STATUS "Git not found, using default version: ${PROJECT_VERSION}")
endif()
