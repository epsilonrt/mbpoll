# Builds mbpoll2, runs its tests and writes a report to paste in an issue. The same command on
# all the systems, in the directory of the sources:
#
#   cmake -P tests/try-mbpoll2.cmake
#
# No Modbus device is needed: the tests start servers and routers on TCP, and control them with
# mbpollctl. With -DREAD, it also reads one, with the options of mbpoll2:
#
#   cmake "-DREAD=-a 10 -b 38400 -r 1 -c 4 /dev/ttyUSB0" -P tests/try-mbpoll2.cmake
#
# It never writes in the device: a command with values to write is refused.
#   -DBUILD_DIR=...  directory of the build, build-try by default
#   -DREPORT=...     file of the report, mbpoll2-report.md by default
cmake_minimum_required(VERSION 3.16)

get_filename_component(source "${CMAKE_CURRENT_LIST_DIR}" DIRECTORY)
if(NOT BUILD_DIR)
  set(BUILD_DIR build-try)
endif()
if(NOT REPORT)
  set(REPORT mbpoll2-report.md)
endif()
get_filename_component(build "${BUILD_DIR}" ABSOLUTE)
get_filename_component(REPORT "${REPORT}" ABSOLUTE)
set(details "")
set(failed "")

# Indented: the form of GitHub already puts the report in a block of code
function(quote text)
  string(STRIP "${text}" text)
  string(REPLACE "\n" "\n    " text "    ${text}")
  set(quoted "${text}" PARENT_SCOPE)
endfunction()

# Runs a command. Its output goes to "output", and to the report if it fails.
function(run step)
  message(STATUS "${step}...")
  execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${source}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
  if(NOT result EQUAL 0)
    string(LENGTH "${output}" length)
    if(length GREATER 6000)
      math(EXPR start "${length} - 6000")
      string(SUBSTRING "${output}" ${start} -1 end)
      set(end "[...]${end}")
    else()
      set(end "${output}")
    endif()
    message(STATUS "${step}: FAILED (${result})")
    set(failed "${step}" PARENT_SCOPE)
    quote("${end}")
    set(details "${details}\n${step} failed (${result}):\n\n${quoted}\n" PARENT_SCOPE)
  endif()
  set(output "${output}" PARENT_SCOPE)
endfunction()

cmake_host_system_information(RESULT cores QUERY NUMBER_OF_LOGICAL_CORES)
run("Configuration" "${CMAKE_COMMAND}" -S "${source}" -B "${build}" -DCMAKE_BUILD_TYPE=Release)
if(NOT failed)
  run("Build" "${CMAKE_COMMAND}" --build "${build}" --config Release --parallel ${cores})
endif()
set(tests "not run")
if(NOT failed)
  get_filename_component(bin "${CMAKE_COMMAND}" DIRECTORY)
  find_program(ctest NAMES ctest ctest3 HINTS "${bin}")
  # The directory is not an option of ctest before CMake 3.20
  run("Tests" "${CMAKE_COMMAND}" -E chdir "${build}" "${ctest}" -C Release --output-on-failure)
  if(output MATCHES "[0-9]+% tests passed, [0-9]+ tests failed out of [0-9]+")
    set(tests "${CMAKE_MATCH_0}")
  endif()
endif()

set(version "not built")
find_program(mbpoll2 mbpoll2 PATHS "${build}/bin/Release" "${build}/bin" NO_DEFAULT_PATH)
if(mbpoll2)
  execute_process(COMMAND "${mbpoll2}" -V OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()

if(READ AND mbpoll2)
  separate_arguments(arguments NATIVE_COMMAND "${READ}")
  # mbpoll2 refuses to write with -c. The options of the user come after, and may change it.
  run("Reading of a device" "${mbpoll2}" -1 -c 1 ${arguments})
  if(NOT failed STREQUAL "Reading of a device")
    # Without the presentation of the program
    string(REGEX REPLACE "^.*(Protocol configuration)" "\\1" output "${output}")
    quote("${output}")
    string(APPEND details "\nReading of a device, ${READ}:\n\n${quoted}\n")
  endif()
endif()

# ---- Report ------------------------------------------------------------------
cmake_host_system_information(RESULT system QUERY OS_NAME)
cmake_host_system_information(RESULT release QUERY OS_RELEASE)
cmake_host_system_information(RESULT processor QUERY OS_PLATFORM)
if(EXISTS /etc/os-release)
  file(STRINGS /etc/os-release name REGEX "^PRETTY_NAME=")
  string(REGEX REPLACE "^PRETTY_NAME=\"?([^\"]*)\"?$" "\\1, " name "${name}")
endif()
file(GLOB compiler "${build}/CMakeFiles/*/CMakeCXXCompiler.cmake")
if(compiler)
  list(GET compiler 0 compiler)
  include("${compiler}")
endif()
set(order "")
if(CMAKE_CXX_BYTE_ORDER)
  string(TOLOWER ", ${CMAKE_CXX_BYTE_ORDER}" order)
  string(REPLACE "_" " " order "${order}")
endif()
if(failed)
  set(result "FAILED")
else()
  set(result "OK")
endif()

string(CONCAT text "mbpoll2 ${version}: ${result}\n\n"
  "- System: ${name}${system} ${release}\n"
  "- Processor: ${processor}${order}\n"
  "- Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}, CMake ${CMAKE_VERSION}\n"
  "- Tests: ${tests}\n${details}")
# The directories often contain the name of the user
string(REPLACE "${build}" "<build>" text "${text}")
string(REPLACE "${source}" "<source>" text "${text}")
foreach(home "$ENV{HOME}" "$ENV{USERPROFILE}")
  if(home MATCHES "^(.*[^/\\])[/\\]*$")
    string(REPLACE "${CMAKE_MATCH_1}" "<home>" text "${text}")
    file(TO_CMAKE_PATH "${CMAKE_MATCH_1}" home)
    string(REPLACE "${home}" "<home>" text "${text}")
  endif()
endforeach()
file(WRITE "${REPORT}" "${text}")

message("\n${text}")
message(STATUS "Report: ${REPORT}")
message(STATUS "Read it, then paste it in https://github.com/epsilonrt/mbpoll/issues/new/choose")
if(failed)
  message(FATAL_ERROR "${failed}: failed")
endif()
