# Checks cmake/MbpollVersion.cmake with a small git repository
cmake_minimum_required(VERSION 3.16)
find_package(Git REQUIRED)
file(REMOVE_RECURSE "${WORK_DIR}")
file(COPY "${SOURCE_DIR}/cmake" DESTINATION "${WORK_DIR}")
file(WRITE "${WORK_DIR}/cmake/version.txt" "$Format:not replaced$\n")
file(WRITE "${WORK_DIR}/show.cmake" "cmake_minimum_required(VERSION 3.16)
include(\"\${CMAKE_CURRENT_LIST_DIR}/cmake/MbpollVersion.cmake\")
message(\"[\${MBPOLL_VERSION}] [\${MBPOLL_VERSION_NUMBER}] [\${MBPOLL_VERSION_DEBIAN}]\")\n")

function(git)
  execute_process(COMMAND ${GIT_EXECUTABLE} -c user.name=test -c user.email=test@localhost
    -c commit.gpgsign=false -c tag.gpgsign=false ${ARGN}
    WORKING_DIRECTORY "${WORK_DIR}" RESULT_VARIABLE result OUTPUT_QUIET)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "git ${ARGN} failed")
  endif()
endfunction()

function(expect full number debian)
  execute_process(COMMAND ${CMAKE_COMMAND} -P "${WORK_DIR}/show.cmake"
    ERROR_VARIABLE found ERROR_STRIP_TRAILING_WHITESPACE)
  string(REGEX REPLACE "g[0-9a-f]+\\]" "gSHA]" found "${found}")
  if(NOT found STREQUAL "[${full}] [${number}] [${debian}]")
    message(FATAL_ERROR "Expected [${full}] [${number}] [${debian}], found: ${found}")
  endif()
endfunction()

expect(2.0.0-dev 2.0.0 2.0.0~dev)
git(init -q)
git(commit -q --allow-empty -m 1)
git(tag v1.5.10)
# The tags of mbpoll 1 are in the history: they do not count
expect(2.0.0-dev+gSHA 2.0.0 2.0.0~dev+gSHA)
git(tag v2.0.0-alpha.1)
expect(2.0.0-alpha.1 2.0.0 2.0.0~alpha.1)
git(commit -q --allow-empty -m 2)
expect(2.0.0-alpha.1+1.gSHA 2.0.0 2.0.0~alpha.1+1.gSHA)
git(tag v2.0.0)
git(tag v1.5.11)
expect(2.0.0 2.0.0 2.0.0)
# A source archive of GitHub
file(WRITE "${WORK_DIR}/cmake/version.txt" "v2.1.3\n")
expect(2.1.3 2.1.3 2.1.3)
