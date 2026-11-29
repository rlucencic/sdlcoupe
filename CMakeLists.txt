# sdlcoupe: the SAM Coupé with SDL 3.
#
#   cmake -S . -B build -G Ninja && cmake --build build
#   build/sdlcoupe --help
#
# The Coupé itself is esp32coupe's (../esp32coupe/components/coupe,
# platform independent), the runtime sdlemu's (../sdlemu), the Z80
# esp32emu's (../esp32emu): all four cloned side by side.
cmake_minimum_required(VERSION 3.20)
project(sdlcoupe C)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(ESP32COUPE_DIR "${CMAKE_CURRENT_LIST_DIR}/../esp32coupe" CACHE PATH "esp32coupe checkout: the SAM Coupé")
if(NOT EXISTS "${ESP32COUPE_DIR}/components/coupe/include/coupe.h")
    message(FATAL_ERROR "No esp32coupe at ${ESP32COUPE_DIR}: clone github.com/rlucencic/esp32coupe beside sdlcoupe")
endif()

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../sdlemu" sdlemu)

file(GLOB COUPE_SOURCES CONFIGURE_DEPENDS "${ESP32COUPE_DIR}/components/coupe/*.c")
add_executable(sdlcoupe
    src/main.c
    ${COUPE_SOURCES})
target_include_directories(sdlcoupe PRIVATE
    src
    "${ESP32COUPE_DIR}/components/coupe/include"
    "${ESP32COUPE_DIR}/components/coupe")
# The Z80 in T-states with the ASIC's memory contention, as esp32coupe's
# sdkconfig.defaults (CONFIG_Z80_TIMING_TSTATES, CONFIG_Z80_CONTENTION)
target_compile_definitions(sdlcoupe PRIVATE CONFIG_Z80_TIMING_TSTATES=1 CONFIG_Z80_CONTENTION=1)
sdlemu_add_cores(sdlcoupe z80)
target_link_libraries(sdlcoupe PRIVATE sdlemu)
target_compile_options(sdlcoupe PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-result)

install(TARGETS sdlcoupe)
