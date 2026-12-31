# Finds the version of mbpoll 2 from the tags v2.*, or from cmake/version.txt in the source
# archives of GitHub, which have no history.
#
#   tag v2.0.0-alpha.1           2.0.0-alpha.1
#   5 commits after this tag     2.0.0-alpha.1+5.g1a2b3c4
#   no tag yet                   2.0.0-dev+g1a2b3c4
#
# Output: MBPOLL_VERSION (full), MBPOLL_VERSION_NUMBER (2.0.0) and MBPOLL_VERSION_DEBIAN,
# where ~ sorts the alphas before the final version.

set(MBPOLL_VERSION "")
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/version.txt" _description LIMIT_COUNT 1)
if(NOT _description MATCHES "^v2\\.")
  set(_description "")
  find_package(Git QUIET)
  if(GIT_FOUND)
    get_filename_component(_root "${CMAKE_CURRENT_LIST_DIR}" DIRECTORY)
    # Only the repository of the sources, not another one around a copy without history: the
    # prefix is empty at the root of a repository. GIT_CEILING_DIRECTORIES would do it too, but
    # the git of MSYS2 takes the colon of D:/ for a separator.
    execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --show-prefix
      WORKING_DIRECTORY "${_root}" RESULT_VARIABLE _result OUTPUT_VARIABLE _prefix
      OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  endif()
  if(GIT_FOUND AND _result EQUAL 0 AND _prefix STREQUAL "")
    execute_process(COMMAND ${GIT_EXECUTABLE} describe --tags --match "v2.*"
      WORKING_DIRECTORY "${_root}" OUTPUT_VARIABLE _description
      OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT _description)
      execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY "${_root}" OUTPUT_VARIABLE _sha
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
      if(_sha)
        set(MBPOLL_VERSION "2.0.0-dev+g${_sha}")
      endif()
    endif()
  endif()
endif()

if(_description)
  # -5-g1a2b3c4: number of commits after the tag
  string(REGEX REPLACE "-([0-9]+)-(g[0-9a-f]+)$" "+\\1.\\2" MBPOLL_VERSION "${_description}")
  string(REGEX REPLACE "^v" "" MBPOLL_VERSION "${MBPOLL_VERSION}")
elseif(NOT MBPOLL_VERSION)
  set(MBPOLL_VERSION "2.0.0-dev")
endif()

if(NOT MBPOLL_VERSION MATCHES "^(2\\.[0-9]+\\.[0-9]+)([-+]|$)")
  message(FATAL_ERROR "'${MBPOLL_VERSION}' is not a version of mbpoll 2")
endif()
set(MBPOLL_VERSION_NUMBER "${CMAKE_MATCH_1}")
string(REGEX REPLACE "^(2\\.[0-9]+\\.[0-9]+)-" "\\1~" MBPOLL_VERSION_DEBIAN "${MBPOLL_VERSION}")
