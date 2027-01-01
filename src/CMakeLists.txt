# What depends on the system is in separate files
if(WIN32)
  set(system windows)
  set(state_directory "") # in files-windows.cpp
elseif(APPLE)
  set(system posix)
  set(state_directory core/state-directory-macos.cpp)
else()
  set(system posix)
  set(state_directory core/state-directory-linux.cpp)
endif()

# Used by both programs, and by the tests
configure_file(core/version.h.in core/version.h @ONLY)
add_library(mbpoll-core STATIC core/data-type.cpp core/number.cpp core/program.cpp
  core/control-protocol.cpp core/files-${system}.cpp core/local-socket-${system}.cpp
  core/lock-file-${system}.cpp core/message-socket.cpp core/registry.cpp ${state_directory}
  core/value-options.cpp core/values.cpp)
target_include_directories(mbpoll-core PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
target_include_directories(mbpoll-core SYSTEM PUBLIC ${MBPOLL_JSON_INCLUDE_DIR})
target_link_libraries(mbpoll-core PUBLIC popl::popl ${MBPOLL_MODBUSPP})
if(WIN32)
  target_link_libraries(mbpoll-core PUBLIC ws2_32)
endif()

add_library(mbpoll2-app STATIC mbpoll2/batch.cpp mbpoll2/configuration.cpp
  mbpoll2/control-server.cpp mbpoll2/daemon.cpp mbpoll2/daemon-${system}.cpp mbpoll2/log.cpp mbpoll2/master-options.cpp
  mbpoll2/mbpoll2.cpp mbpoll2/poller.cpp mbpoll2/service.cpp
  mbpoll2/service-control.cpp mbpoll2/service-options.cpp mbpoll2/slave-access.cpp
  mbpoll2/stop-signal-${system}.cpp mbpoll2/text-output.cpp)
target_link_libraries(mbpoll2-app PUBLIC mbpoll-core)
add_executable(mbpoll2 mbpoll2/main.cpp)
target_link_libraries(mbpoll2 PRIVATE mbpoll2-app)

add_library(mbpollctl-app STATIC mbpollctl/command.cpp mbpollctl/control-client.cpp
  mbpollctl/mbpollctl.cpp mbpollctl/service-commands.cpp mbpollctl/value-commands.cpp)
target_link_libraries(mbpollctl-app PUBLIC mbpoll-core)
add_executable(mbpollctl mbpollctl/main.cpp)
target_link_libraries(mbpollctl PRIVATE mbpollctl-app)

foreach(target mbpoll-core mbpoll2-app mbpoll2 mbpollctl-app mbpollctl)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /utf-8)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
  endif()
endforeach()
