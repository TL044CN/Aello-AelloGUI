
find_package(Git QUIET)

set(PROJECT_VERSION_DEFAULT_MAJOR_MINOR "1.0")

if(Git_FOUND)
    # Tags encode MAJOR.MINOR only (e.g. "1.2", "v2.0") - PATCH isn't stored in the tag,
    # it's however many commits have landed since it. Tries a "v"-prefixed pattern first,
    # then an unprefixed one, since a repo's tag history may predate that convention (a
    # legacy three-component tag like "0.1.2" still matches - only its own MAJOR.MINOR
    # prefix is read below, its trailing component is ignored rather than treated as a
    # starting patch value). Use ANNOTATED tags (`git tag -a`), not lightweight ones -
    # when two tags land on the same commit (e.g. bumping straight from 1.2 to 1.3 with
    # no commits between), `git describe` only reliably prefers the most recently created
    # one for annotated tags; lightweight tags carry no creation-time metadata, so that
    # tie-break is unspecified and can silently pick the older tag instead.
    foreach(TAG_MATCH_PATTERN "v[0-9]*.[0-9]*" "[0-9]*.[0-9]*")
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags --long --match "${TAG_MATCH_PATTERN}" HEAD
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE GIT_DESCRIBE_OUTPUT
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(GIT_DESCRIBE_OUTPUT)
            break()
        endif()
    endforeach()

    if(GIT_DESCRIBE_OUTPUT)
        # --long always appends "-<commits-since-tag>-g<hash>", even when the count is 0
        # (HEAD IS the tagged commit) - unlike describe's default, abbreviated form,
        # which would omit that suffix entirely in that case.
        string(REGEX MATCH "^(.*)-([0-9]+)-g[0-9a-fA-F]+$" _ "${GIT_DESCRIBE_OUTPUT}")
        set(GIT_TAG_NAME "${CMAKE_MATCH_1}")
        set(COMMITS_SINCE_TAG "${CMAKE_MATCH_2}")

        string(REGEX REPLACE "^v" "" GIT_TAG_NAME "${GIT_TAG_NAME}")
        if(GIT_TAG_NAME MATCHES "^([0-9]+)\\.([0-9]+)")
            set(PROJECT_VERSION "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${COMMITS_SINCE_TAG}")
            message(STATUS "Version determined from Git tag '${GIT_TAG_NAME}' + ${COMMITS_SINCE_TAG} commit(s) since: ${PROJECT_VERSION}")
        else()
            set(PROJECT_VERSION "${PROJECT_VERSION_DEFAULT_MAJOR_MINOR}.${COMMITS_SINCE_TAG}")
            message(STATUS "Git tag '${GIT_TAG_NAME}' doesn't start with MAJOR.MINOR, using default major.minor: ${PROJECT_VERSION}")
        endif()
    else()
        # No matching MAJOR.MINOR tag anywhere in this branch's history - falls back to a
        # default MAJOR.MINOR, with PATCH still meaningfully tracking total commit count
        # rather than pinning at 0 forever until the first tag is created.
        execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-list --count HEAD
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE COMMIT_COUNT
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(NOT COMMIT_COUNT)
            set(COMMIT_COUNT 0)
        endif()
        set(PROJECT_VERSION "${PROJECT_VERSION_DEFAULT_MAJOR_MINOR}.${COMMIT_COUNT}")
        message(STATUS "No matching Git tag found, using default major.minor with commit count: ${PROJECT_VERSION}")
    endif()
else()
    set(PROJECT_VERSION "${PROJECT_VERSION_DEFAULT_MAJOR_MINOR}.0")
    message(STATUS "Git not found, using default version: ${PROJECT_VERSION}")
endif()
