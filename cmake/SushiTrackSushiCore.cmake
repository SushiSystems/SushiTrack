# SushiTrackSushiCore.cmake
# SushiTrack - https://github.com/SushiSystems/SushiTrack
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Puts the cmake folder of the installed sushicore package on CMAKE_MODULE_PATH, where
# include(SushiBuild) looks. The CLI passes the folder itself; a standalone configure asks the
# Python interpreter's sushicore for it, so no machine path is kept.
function(sushitrack_find_sushicore_modules)
    foreach(folder IN LISTS CMAKE_MODULE_PATH)
        if(EXISTS "${folder}/SushiBuild.cmake")
            return()
        endif()
    endforeach()
    find_package(Python 3.11 QUIET COMPONENTS Interpreter)
    if(NOT Python_Interpreter_FOUND)
        message(FATAL_ERROR "include(SushiBuild) needs the sushicore package, and no "
                            "Python 3.11 interpreter was found to ask for its cmake folder")
    endif()
    execute_process(
        COMMAND "${Python_EXECUTABLE}" -c
                "import sushicore.cmake_modules as m; print(m.K_CMAKE_MODULES.as_posix())"
        OUTPUT_VARIABLE folder
        ERROR_VARIABLE error
        RESULT_VARIABLE result
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT result EQUAL 0 OR NOT EXISTS "${folder}/SushiBuild.cmake")
        message(FATAL_ERROR "${Python_EXECUTABLE} has no sushicore package with "
                            "SushiBuild.cmake; install the CLI with pip install -e ./cli. "
                            "${error}")
    endif()
    message(STATUS "Found the sushicore CMake modules: ${folder}")
    set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${folder}" PARENT_SCOPE)
endfunction()
