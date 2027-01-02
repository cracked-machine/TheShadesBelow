# Restarts this workspace's clangd so its background index picks up added/removed files. Run at build time after the
# game relinks (see RESTART_CLANGD_AFTER_BUILD in CMakeLists.txt). Only the clangd whose working directory is SRC_DIR is
# stopped, leaving other workspaces' servers alone; the VS Code clangd extension starts a fresh one by itself.
# Does nothing when clangd isn't running, and never fails the build.
if(NOT CMAKE_HOST_UNIX OR NOT EXISTS /proc)
    return()
endif()
find_program(PGREP pgrep)
find_program(KILL kill)
if(NOT PGREP OR NOT KILL)
    return()
endif()

execute_process(COMMAND ${PGREP} -x clangd OUTPUT_VARIABLE _pids OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET
                RESULT_VARIABLE _pgrep_rc)
if(NOT _pgrep_rc EQUAL 0 OR _pids STREQUAL "")
    return()
endif()

string(REPLACE "\n" ";" _pids "${_pids}")
set(_restarted "")
foreach(_pid IN LISTS _pids)
    # the process may have exited since pgrep, or belong to another user: skip it if its cwd can't be read
    if(NOT EXISTS /proc/${_pid}/cwd)
        continue()
    endif()
    file(READ_SYMLINK /proc/${_pid}/cwd _cwd)
    if(_cwd STREQUAL SRC_DIR)
        execute_process(COMMAND ${KILL} ${_pid} RESULT_VARIABLE _kill_rc OUTPUT_QUIET ERROR_QUIET)
        if(_kill_rc EQUAL 0)
            list(APPEND _restarted ${_pid})
        endif()
    endif()
endforeach()

if(_restarted)
    message(STATUS "Restarted clangd (pid ${_restarted}) so it re-indexes")
endif()
