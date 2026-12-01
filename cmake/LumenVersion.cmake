# Project LUMEN - build metadata.
#
# The firmware prints these over USB serial in response to `info`, so a
# diagnostic log the owner sends back can be tied to an exact commit and
# toolchain. A dirty working tree is reported as such rather than hidden.

find_package(Git QUIET)

set(LUMEN_GIT_COMMIT "unknown")
set(LUMEN_GIT_DIRTY "unknown")
set(LUMEN_GIT_BRANCH "unknown")

if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --short=12 HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE LUMEN_GIT_COMMIT
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --abbrev-ref HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE LUMEN_GIT_BRANCH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    execute_process(
        COMMAND ${GIT_EXECUTABLE} status --porcelain
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE _lumen_git_status
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(_lumen_git_status STREQUAL "")
        set(LUMEN_GIT_DIRTY "clean")
    else()
        set(LUMEN_GIT_DIRTY "dirty")
    endif()
    if(LUMEN_GIT_COMMIT STREQUAL "")
        set(LUMEN_GIT_COMMIT "unknown")
    endif()
endif()

# Deliberately NOT embedding a wall-clock build timestamp: it would make every
# rebuild produce a different binary and defeat the reproducibility check in
# scripts/verify_reproducible.sh. The commit hash identifies the source, and
# dist/BUILD_METADATA.txt records when a release artifact was produced.
