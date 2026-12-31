# Used by both programs, and by the tests
configure_file(core/version.h.in core/version.h @ONLY)
add_library(mbpoll-core STATIC core/data-type.cpp core/number.cpp core/program.cpp)
target_include_directories(mbpoll-core PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(mbpoll-core PUBLIC popl::popl ${MBPOLL_MODBUSPP})

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(rts_pin mbpoll2/rts-pin-linux.cpp)
else()
  set(rts_pin mbpoll2/rts-pin-none.cpp)
endif()
add_library(mbpoll2-app STATIC mbpoll2/batch.cpp mbpoll2/master-options.cpp
  mbpoll2/mbpoll2.cpp mbpoll2/poller.cpp ${rts_pin} mbpoll2/text-output.cpp)
target_link_libraries(mbpoll2-app PUBLIC mbpoll-core)
add_executable(mbpoll2 mbpoll2/main.cpp)
target_link_libraries(mbpoll2 PRIVATE mbpoll2-app)

add_library(mbpollctl-app STATIC mbpollctl/mbpollctl.cpp)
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
