# Writes src/git-revision.h with the date and hash of the last git commit:
#
#   #define GIT_REVISION "2026-12-15 - 28ceaebc"
#
# Run as a script:
#
#   cmake -DELOG_ROOT=<source dir> -P cmake/git-revision.cmake
#
# The file is only rewritten if its content changes, so it does not trigger
# rebuilds. Outside a git checkout (e.g. in a source archive), an existing
# git-revision.h is kept; if there is none, an empty revision is written.

if (NOT ELOG_ROOT)
  get_filename_component(ELOG_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
endif ()
set(output "${ELOG_ROOT}/src/git-revision.h")

set(rev "")
find_program(GIT_EXECUTABLE git)
if (GIT_EXECUTABLE)
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" log -n 1 --pretty=format:%ad\ -\ %h --date=short
    WORKING_DIRECTORY "${ELOG_ROOT}"
    OUTPUT_VARIABLE rev
    ERROR_QUIET
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE result)
  if (NOT result EQUAL 0)
    set(rev "")
  endif ()
endif ()

if (rev STREQUAL "" AND EXISTS "${output}")
  return()
endif ()

set(content "#define GIT_REVISION \"${rev}\"\n")
if (EXISTS "${output}")
  file(READ "${output}" old)
  if (old STREQUAL content)
    return()
  endif ()
endif ()
file(WRITE "${output}" "${content}")
