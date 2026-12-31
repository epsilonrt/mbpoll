# No hardware is needed

add_executable(test-program test-program.cpp)
target_link_libraries(test-program PRIVATE mbpoll2-app mbpollctl-app)
add_test(NAME test-program COMMAND test-program)

foreach(test test-number test-data-type)
  add_executable(${test} ${test}.cpp)
  target_link_libraries(${test} PRIVATE mbpoll-core)
  add_test(NAME ${test} COMMAND ${test})
endforeach()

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

# The version found from the tags
add_test(NAME test-version COMMAND ${CMAKE_COMMAND}
  "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}" "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/version"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/test-version.cmake")

get_property(tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${tests} PROPERTIES TIMEOUT 60)
