# Servers in the background, with the real programs:
#   cmake -DMBPOLL2=... -DMBPOLLCTL=... -DWORK_DIR=... -P test-background.cmake
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")
set(ENV{MBPOLL_STATE_DIR} state)
foreach(i 1 2)
  file(WRITE "${WORK_DIR}/${i}.json" "{\"mode\": \"tcp\", \"connection\": \"127.0.0.1\", \"settings\": \"1518${i}\", "
    "\"recovery-link\": true, \"slaves\": [{\"id\": 10, \"blocks\": [{\"table\": \"holding-register\", "
    "\"quantity\": 2, \"values\": [10${i}]}]}]}")
endforeach()

# Nothing may remain, even after a failure
function(fail)
  foreach(n 1 2 3)
    execute_process(COMMAND "${MBPOLLCTL}" stop ${n} WORKING_DIRECTORY "${WORK_DIR}" OUTPUT_QUIET ERROR_QUIET)
  endforeach()
  message(FATAL_ERROR ${ARGN})
endfunction()

# Runs a command, and checks its exit code and its two outputs (regular expressions)
function(check code out err)
  execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK_DIR}" TIMEOUT 20
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
  if(NOT result EQUAL code OR NOT output MATCHES "${out}" OR NOT error MATCHES "${err}")
    fail("${ARGN}: ${result}\n${output}\n${error}")
  endif()
endfunction()

# The number is the only output. The port is open when the command returns.
check(0 "^1[\r\n]+$" "mbpollctl stop 1" "${MBPOLL2}" -S 1.json)
check(0 "101" "" "${MBPOLL2}" -1 -a 10 -p 15181 127.0.0.1)
check(0 "^2[\r\n]+$" "" "${MBPOLL2}" -S 2.json --log-file 2.log -v)
check(0 "102" "" "${MBPOLL2}" -1 -a 10 -p 15182 127.0.0.1)
check(0 "1  server .* 15181 .*2  server .* 15182 " "^$" "${MBPOLLCTL}" list)
check(0 "102" "^$" "${MBPOLLCTL}" read 2 -a 10)
check(0 "number 1 for mbpollctl.*server on 127.0.0.1" "^$" "${MBPOLLCTL}" log 1)
check(0 "Log[.]+: [^\r\n]*2[.]log" "^$" "${MBPOLLCTL}" status 2)

# The reason of a failure comes back to the user, and nothing keeps running
check(1 "^$" "^mbpoll2: Cannot open the server: 127.0.0.1:15181: " "${MBPOLL2}" -S 1.json)
check(1 "^$" "^mbpoll2: failed to open no-such-file.json: " "${MBPOLL2}" -S no-such-file.json)
check(1 "^$" "^mbpoll2: Cannot open the log file no-such-directory/log: " "${MBPOLL2}" -S 1.json --log-file no-such-directory/log)
check(1 "^$" "Try -h for help" "${MBPOLL2}" -S 1.json -a 1)
check(1 "^$" "no running server" "${MBPOLLCTL}" status 3)

check(0 "^$" "^$" "${MBPOLLCTL}" stop 1)
check(0 "info: stopped" "^$" "${MBPOLLCTL}" log 1)
check(0 "^1[\r\n]+$" "" "${MBPOLL2}" -S 1.json)
check(0 "^$" "^$" "${MBPOLLCTL}" stop 1)
check(0 "^$" "^$" "${MBPOLLCTL}" stop 2)
check(0 "^$" "No server nor router is running" "${MBPOLLCTL}" list)
file(READ "${WORK_DIR}/2.log" log)
if(NOT log MATCHES "debug: .*info: stopped")
  fail("2.log: ${log}")
endif()
