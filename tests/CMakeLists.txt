# No hardware is needed

add_executable(test-program test-program.cpp)
target_link_libraries(test-program PRIVATE mbpoll2-app mbpollctl-app)
add_test(NAME test-program COMMAND test-program)

foreach(test test-number test-data-type test-batch test-master-options test-poller test-rts-pin)
  add_executable(${test} ${test}.cpp)
  target_link_libraries(${test} PRIVATE mbpoll2-app)
  add_test(NAME ${test} COMMAND ${test})
endforeach()
if(MBPOLL_HAS_GPIO)
  target_compile_definitions(test-rts-pin PRIVATE MBPOLL_HAS_GPIO)
endif()
# The RtsPin of test-poller replaces that of the library: no line of the computer is used
target_sources(test-poller PRIVATE fake-rts-pin.cpp)
# The simulated serial line of test-poller needs pseudo-terminals
if(UNIX AND NOT MBPOLL_SYSTEM_MODBUSPP)
  target_compile_definitions(test-poller PRIVATE MBPOLL_TEST_RTU)
  target_include_directories(test-poller PRIVATE "${PROJECT_SOURCE_DIR}/3rdparty/libmodbuspp/tests")

  # The same commands with mbpoll 1, if it is installed: -DMBPOLL1=/usr/bin/mbpoll
  add_executable(run-device run-device.cpp)
  target_link_libraries(run-device PRIVATE ${MBPOLL_MODBUSPP})
  target_include_directories(run-device PRIVATE "${PROJECT_SOURCE_DIR}/3rdparty/libmodbuspp/tests")
  if(MBPOLL1)
    add_test(NAME compare-with-mbpoll1 COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/compare-with-mbpoll1"
      ${MBPOLL1} $<TARGET_FILE:mbpoll2> $<TARGET_FILE:run-device>)
  endif()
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
  "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/test-documentation.cmake")

# The version found from the tags
add_test(NAME test-version COMMAND ${CMAKE_COMMAND}
  "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}" "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/version"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/test-version.cmake")

get_property(tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${tests} PROPERTIES TIMEOUT 60)
