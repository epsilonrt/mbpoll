# Test targets for mbpoll
# Unit tests for serial module functions

# Enable testing with CTest
enable_testing()

# Serial module tests
add_executable(test_serial test_serial.c ../src/serial.c)
target_include_directories(test_serial PRIVATE ../src)
add_test(NAME test_serial COMMAND test_serial)

# Utils module tests
add_executable(test_utils test_utils.c ../src/utils.c)
target_include_directories(test_utils PRIVATE ../src)
target_compile_definitions(test_utils PRIVATE SKIP_FAILURE_EXIT)
add_test(NAME test_utils COMMAND test_utils)

# Levels of the GPIO pin used for RTS, with a fake piduino library. Not on
# Windows, which has no GPIO pin
if(UNIX)
  add_executable(test_custom_rts test_custom_rts.c ../src/custom-rts.c)
  target_include_directories(test_custom_rts PRIVATE include ../src)
  target_compile_definitions(test_custom_rts PRIVATE MBPOLL_GPIO_RTS)
  add_test(NAME test_custom_rts COMMAND test_custom_rts)
endif()

# These tests use assert(), which Release mode disables
target_compile_options(test_serial PRIVATE -UNDEBUG)
target_compile_options(test_utils PRIVATE -UNDEBUG)

# Replace the libmodbus connect function to inspect the configured
# timeout without opening a network connection or requiring a Modbus device.
if(UNIX)
  add_executable(test_connect_timeout test_connect_timeout.c
    ../src/custom-rts.c ../src/serial.c ../src/chipio.c ../src/utils.c)
  target_include_directories(test_connect_timeout PRIVATE
    ${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src ${PROJECT_BINARY_DIR}
    ${LIBMODBUS_INCLUDE_DIRS})
  target_compile_definitions(test_connect_timeout PRIVATE SKIP_FAILURE_EXIT)
  target_link_directories(test_connect_timeout PRIVATE ${LIBMODBUS_LIBRARY_DIRS})
  target_link_libraries(test_connect_timeout PRIVATE ${LIBMODBUS_LIBRARIES} m)
  add_test(NAME test_connect_timeout_default
    COMMAND test_connect_timeout 1 0 -m tcp -1 127.0.0.1)
  add_test(NAME test_connect_timeout_fractional
    COMMAND test_connect_timeout 0 750000 -m tcp -o 0.75 -1 127.0.0.1)
  add_test(NAME test_connect_timeout_slow
    COMMAND test_connect_timeout 10 0 -m tcp -o 10 -1 127.0.0.1)

  # The settings are displayed even if the port cannot be opened
  if(NOT MBPOLL_GPIO_RTS)
    add_test(NAME test_settings_displayed COMMAND mbpoll -m rtu -1 /dev/no-such-port)
    set_tests_properties(test_settings_displayed PROPERTIES
      PASS_REGULAR_EXPRESSION "/dev/no-such-port, +19200-8E1")
  endif()

  # The program itself, with simulated slaves
  add_executable(test_rtu test_rtu.c)
  # On ARM, libpiduino stops any program on a machine that is not a supported board
  if(NOT MBPOLL_GPIO_RTS)
    add_test(NAME test_rtu COMMAND test_rtu $<TARGET_FILE:mbpoll>)
    set_tests_properties(test_rtu PROPERTIES TIMEOUT 60)
  endif()
endif()

if(WIN32)
  # The reason must be displayed, not "No error"
  add_test(NAME test_absent_port COMMAND mbpoll -m rtu -1 COM250)
  set_tests_properties(test_absent_port PROPERTIES
    PASS_REGULAR_EXPRESSION "Connection failed: No such file or directory")
endif()
