cmake_minimum_required(VERSION 3.16)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/MbpollVersion.cmake")
project(mbpoll2
  VERSION ${MBPOLL_VERSION_NUMBER}
  DESCRIPTION "Modbus master, server and router for the command line"
  HOMEPAGE_URL "https://github.com/epsilonrt/mbpoll"
  LANGUAGES C CXX)

include(GNUInstallDirs)

option(MBPOLL_SYSTEM_MODBUSPP
  "Use the libmodbuspp of the system instead of including ours" OFF)
option(MBPOLL_SANITIZERS "Build with the address and undefined behaviour sanitizers" OFF)
option(MBPOLL_THREAD_SANITIZER "Build with the thread sanitizer" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Type of build" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")

# On Windows, each program is a single file: no DLL of the compiler
if(NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
if(MINGW)
  add_link_options(-static)
endif()

if(MBPOLL_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
elseif(MBPOLL_THREAD_SANITIZER)
  add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
  add_link_options(-fsanitize=thread)
endif()

# ---- Libraries ---------------------------------------------------------------
foreach(submodule popl libmodbuspp)
  if(submodule STREQUAL "libmodbuspp" AND MBPOLL_SYSTEM_MODBUSPP)
    continue()
  endif()
  if(NOT EXISTS "${PROJECT_SOURCE_DIR}/3rdparty/${submodule}/CMakeLists.txt")
    message(FATAL_ERROR "3rdparty/${submodule} is missing, run: git submodule update --init --recursive")
  endif()
endforeach()

add_subdirectory(3rdparty/popl EXCLUDE_FROM_ALL)
if(MBPOLL_SYSTEM_MODBUSPP)
  find_package(modbuspp CONFIG REQUIRED)
  set(MBPOLL_MODBUSPP modbuspp::modbuspp)
  find_package(nlohmann_json 3.7 REQUIRED)
  get_target_property(MBPOLL_JSON_INCLUDE_DIR nlohmann_json::nlohmann_json INTERFACE_INCLUDE_DIRECTORIES)
else()
  add_subdirectory(3rdparty/libmodbuspp EXCLUDE_FROM_ALL)
  set(MBPOLL_MODBUSPP modbuspp::modbuspp-static)
  set(MBPOLL_JSON_INCLUDE_DIR "${PROJECT_SOURCE_DIR}/3rdparty/libmodbuspp/3rdparty/json/include")
endif()

# No warning from its headers
get_target_property(_modbuspp ${MBPOLL_MODBUSPP} ALIASED_TARGET)
if(NOT _modbuspp)
  set(_modbuspp ${MBPOLL_MODBUSPP})
endif()
get_target_property(_includes ${_modbuspp} INTERFACE_INCLUDE_DIRECTORIES)
set_property(TARGET ${_modbuspp} APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_includes}")

# ---- Programs ----------------------------------------------------------------
if(WIN32)
  # Otherwise the headers of Windows define min and max as macros
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()
add_subdirectory(src)

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

# ---- Installation ------------------------------------------------------------
install(TARGETS mbpoll2 mbpollctl RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

if(NOT WIN32)
  install(FILES doc/mbpoll2.1 doc/mbpollctl.1 DESTINATION "${CMAKE_INSTALL_MANDIR}/man1")
  foreach(program mbpoll2 mbpollctl)
    install(FILES contrib/${program}.bash
      DESTINATION "${CMAKE_INSTALL_DATADIR}/bash-completion/completions" RENAME ${program})
    install(FILES contrib/_${program} DESTINATION "${CMAKE_INSTALL_DATADIR}/zsh/site-functions")
  endforeach()
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # An example, to be copied in /etc/systemd/system
  install(FILES contrib/mbpoll2@.service DESTINATION "${CMAKE_INSTALL_DOCDIR}/examples")
endif()

# The licenses of the libraries included in the programs must come with them
install(FILES COPYING DESTINATION "${CMAKE_INSTALL_DOCDIR}")
install(FILES 3rdparty/popl/LICENSE DESTINATION "${CMAKE_INSTALL_DOCDIR}" RENAME COPYING.popl)
if(NOT MBPOLL_SYSTEM_MODBUSPP)
  install(FILES 3rdparty/libmodbuspp/COPYING.LESSER
    DESTINATION "${CMAKE_INSTALL_DOCDIR}" RENAME COPYING.libmodbuspp)
  install(FILES 3rdparty/libmodbuspp/3rdparty/libmodbus/COPYING.LESSER
    DESTINATION "${CMAKE_INSTALL_DOCDIR}" RENAME COPYING.libmodbus)
  install(FILES 3rdparty/libmodbuspp/3rdparty/json/LICENSE.MIT
    DESTINATION "${CMAKE_INSTALL_DOCDIR}" RENAME COPYING.nlohmann-json)
endif()

configure_file(cmake/uninstall.cmake.in uninstall.cmake @ONLY)
add_custom_target(uninstall COMMAND ${CMAKE_COMMAND} -P "${PROJECT_BINARY_DIR}/uninstall.cmake")

# ---- Debian package ----------------------------------------------------------
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(CPACK_GENERATOR DEB)
  set(CPACK_PACKAGE_CONTACT "Pascal JEAN <epsilonrt@epsilonrt.fr>")
  set(CPACK_PACKAGE_DESCRIPTION_FILE "${PROJECT_SOURCE_DIR}/package_description.txt")
  set(CPACK_STRIP_FILES ON)
  set(CPACK_DEBIAN_PACKAGE_VERSION "${MBPOLL_VERSION_DEBIAN}")
  set(CPACK_DEBIAN_PACKAGE_SECTION utils)
  set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
  # Not a dependency: the package must stay installable without our APT repository
  set(CPACK_DEBIAN_PACKAGE_RECOMMENDS piduino-archive-keyring)
  find_program(DPKG dpkg)
  if(DPKG)
    execute_process(COMMAND ${DPKG} --print-architecture
      OUTPUT_VARIABLE CPACK_DEBIAN_PACKAGE_ARCHITECTURE OUTPUT_STRIP_TRAILING_WHITESPACE)
  endif()
  # GitHub replaces the ~ of the file names
  set(CPACK_PACKAGE_FILE_NAME
    "mbpoll2_${MBPOLL_VERSION}_${CPACK_DEBIAN_PACKAGE_ARCHITECTURE}")
  include(CPack)
endif()

message(STATUS "mbpoll ${MBPOLL_VERSION}, ${CMAKE_BUILD_TYPE}")
