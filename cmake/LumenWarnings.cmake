# Project LUMEN - shared warning configuration.
#
# Applied only to project-owned targets. The Pico SDK and third-party code are
# deliberately left alone: turning these warnings on for vendored sources
# produces noise we cannot fix and would hide warnings in our own code.

option(LUMEN_WERROR "Treat warnings in project-owned code as errors" ON)

function(lumen_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(LUMEN_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
        return()
    endif()

    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wcast-qual
        -Wdouble-promotion
        -Wundef
        -Wold-style-cast
        -Wnon-virtual-dtor
        -Woverloaded-virtual
        -Wformat=2
        -Wswitch-enum
    )

    # GCC-only diagnostics that Clang does not recognise.
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE
            -Wduplicated-cond
            -Wduplicated-branches
            -Wlogical-op
        )
        # -Wuseless-cast is deliberately NOT enabled. The same engine sources
        # are compiled for a 64-bit host and a 32-bit target, where size_t and
        # uint32_t are different types. A cast that is necessary on one is
        # "useless" on the other, so the warning would make portable code
        # impossible to write without per-platform #ifdefs.
    endif()

    if(LUMEN_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# Warnings for firmware code.
#
# The Pico SDK distributes its own sources through INTERFACE libraries, so SDK
# and TinyUSB .c files are compiled as part of OUR target and inherit OUR
# compile options. With -Werror on the target, a diagnostic that SDK code trips
# fails the build with no source we can fix.
#
# Two bad answers were available: drop -Werror for firmware, or drop every
# diagnostic the SDK happens to violate (which includes -Wsign-conversion and
# -Wswitch-enum, two of the most useful ones for embedded code).
#
# Instead, the strict set is applied per source file to the files this project
# owns, and only a conservative baseline is applied to the whole target. SDK
# sources arrive via INTERFACE_SOURCES and are not listed in the target's
# SOURCES property, so they get the baseline and nothing more.
function(lumen_apply_firmware_warnings target)
    # Baseline, applied to everything compiled into the target including SDK
    # sources. The SDK builds cleanly at this level.
    target_compile_options(${target} PRIVATE -Wall -Wextra)
    if(LUMEN_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()

    set(_lumen_strict
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wcast-qual
        -Wdouble-promotion
        -Wundef
        -Wold-style-cast
        -Wnon-virtual-dtor
        -Woverloaded-virtual
        -Wswitch-enum
        -Wformat=2
    )
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        list(APPEND _lumen_strict -Wduplicated-cond -Wlogical-op)
    endif()

    # -Wpedantic is deliberately excluded even for our own files: they include
    # SDK headers, which use GCC extensions on purpose.

    get_target_property(_lumen_srcs ${target} SOURCES)
    if(_lumen_srcs)
        set_source_files_properties(${_lumen_srcs}
            TARGET_DIRECTORY ${target}
            PROPERTIES COMPILE_OPTIONS "${_lumen_strict}"
        )
    endif()
endfunction()

# Warnings for test code. Tests deliberately perform narrowing casts and
# sign-mixing comparisons to probe boundary behaviour, so the conversion
# diagnostics are dropped here; everything that catches a real mistake stays.
function(lumen_apply_test_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(LUMEN_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
        return()
    endif()
    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wnon-virtual-dtor
        -Wformat=2
    )
    if(LUMEN_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# Host-only hardening: sanitizers and assertions. Not applied to firmware, where
# there is no runtime to report into and no room for the instrumentation.
function(lumen_apply_host_sanitizers target)
    if(NOT LUMEN_SANITIZE)
        return()
    endif()
    if(MSVC)
        message(STATUS "LUMEN_SANITIZE: not supported with MSVC, ignoring")
        return()
    endif()
    target_compile_options(${target} PRIVATE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -fno-sanitize-recover=all
    )
    target_link_options(${target} PRIVATE -fsanitize=address,undefined)
endfunction()
