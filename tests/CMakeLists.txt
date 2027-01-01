# No hardware is needed

add_executable(test-program test-program.cpp)
target_link_libraries(test-program PRIVATE mbpoll2-app mbpollctl-app)
add_test(NAME test-program COMMAND test-program)

foreach(test test-number test-data-type test-batch test-log test-master-options test-poller
    test-service-options test-service test-configuration test-control-server test-registry
    test-mbpollctl)
  add_executable(${test} ${test}.cpp)
  target_link_libraries(${test} PRIVATE mbpoll2-app)
  add_test(NAME ${test} COMMAND ${test})
endforeach()
target_link_libraries(test-mbpollctl PRIVATE mbpollctl-app)
# The simulated serial line of test-poller needs pseudo-terminals
if(UNIX AND NOT MBPOLL_SYSTEM_MODBUSPP)
  target_compile_definitions(test-poller PRIVATE MBPOLL_TEST_RTU)
  # fake-rts-gpio.cpp replaces a part of libmodbuspp: no GPIO line of the computer is used
  target_sources(test-poller PRIVATE fake-rts-gpio.cpp)
  target_include_directories(test-poller PRIVATE "${PROJECT_SOURCE_DIR}/3rdparty/libmodbuspp/tests"
    "${PROJECT_SOURCE_DIR}/3rdparty/libmodbuspp/src")

  target_compile_definitions(test-service PRIVATE MBPOLL_TEST_RTU)
  target_include_directories(test-service PRIVATE "${PROJECT_SOURCE_DIR}/3rdparty/libmodbuspp/tests")

  # The same commands with mbpoll 1, if it is installed: -DMBPOLL1=/usr/bin/mbpoll
  add_executable(run-device run-device.cpp)
  target_link_libraries(run-device PRIVATE ${MBPOLL_MODBUSPP})
  target_include_directories(run-device PRIVATE "${PROJECT_SOURCE_DIR}/3rdparty/libmodbuspp/tests")
  if(MBPOLL1)
    add_test(NAME compare-with-mbpoll1 COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/compare-with-mbpoll1"
      ${MBPOLL1} $<TARGET_FILE:mbpoll2> $<TARGET_FILE:run-device>)
  endif()
endif()

# The real programs, in the background. execute_process() waits until nobody has the output of the
# command any more: it would not end if the server kept it.
add_test(NAME test-background COMMAND ${CMAKE_COMMAND} "-DMBPOLL2=$<TARGET_FILE:mbpoll2>"
  "-DMBPOLLCTL=$<TARGET_FILE:mbpollctl>" "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/background"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/test-background.cmake")

if(UNIX)
  # Signals, sent to the program itself
  add_test(NAME test-stop-signal COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/test-stop-signal.sh"
    $<TARGET_FILE:mbpoll2> "${CMAKE_CURRENT_BINARY_DIR}/stop-signal")
  add_test(NAME test-instances COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/test-instances.sh"
    $<TARGET_FILE:mbpoll2> $<TARGET_FILE:mbpollctl> "${CMAKE_CURRENT_BINARY_DIR}/instances")
endif()

# The Modbus library included in the programs works: a master and a server in the same program
add_executable(test-modbuspp test-modbuspp.cpp)
target_link_libraries(test-modbuspp PRIVATE ${MBPOLL_MODBUSPP})
add_test(NAME test-modbuspp COMMAND test-modbuspp)

# The programs themselves
foreach(program mbpoll2 mbpollctl)
  add_test(NAME ${program}-version COMMAND ${program} -V)
  string(REGEX REPLACE "([.+])" "[\\1]" version "${MBPOLL_VERSION}")
  set_tests_properties(${program}-version PROPERTIES PASS_REGULAR_EXPRESSION "^${version}[\r\n]+$")
  add_test(NAME ${program}-no-argument COMMAND ${program})
  set_tests_properties(${program}-no-argument PROPERTIES WILL_FAIL TRUE)
endforeach()

# The options are described everywhere
add_test(NAME test-documentation COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:mbpoll2>"
  -DNAME=mbpoll2 -DOPTIONS=25 "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/test-documentation.cmake")
add_test(NAME test-documentation-ctl COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:mbpollctl>"
  -DNAME=mbpollctl -DOPTIONS=15 "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/test-documentation.cmake")

# The version found from the tags
add_test(NAME test-version COMMAND ${CMAKE_COMMAND}
  "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}" "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/version"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/test-version.cmake")

get_property(tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${tests} PROPERTIES TIMEOUT 60)
# Not the directory of the user, and one for each test: they may run at the same time. The path of
# a socket must be short, so it is relative.
foreach(test ${tests})
  file(REMOVE_RECURSE "${CMAKE_CURRENT_BINARY_DIR}/state/${test}")
  set_tests_properties(${test} PROPERTIES ENVIRONMENT "MBPOLL_STATE_DIR=state/${test}")
endforeach()
