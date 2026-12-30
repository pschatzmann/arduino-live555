cmake_minimum_required(VERSION 3.13)
project(live555 VERSION 0.2.0 LANGUAGES C CXX)

# Desktop build of LIVE555 (replaces the old genMakefiles/make based build).
#   cmake -S . -B build && cmake --build build -j
# The Arduino/ESP32 build is done by the Arduino IDE using the src/ directory.

option(LIVE555_BUILD_TESTPROGS "Build the programs in testProgs" ON)
option(LIVE555_BUILD_SERVERS   "Build mediaServer, proxyServer and hlsProxy" ON)
option(LIVE555_USE_OPENSSL     "Link against OpenSSL (RTSPS / SRTP support)" ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(LIVE555_DEFINES SOCKLEN_T=socklen_t _LARGEFILE_SOURCE=1 _FILE_OFFSET_BITS=64
    ALLOW_RTSP_SERVER_PORT_REUSE=1 BSD=1)

if(LIVE555_USE_OPENSSL)
  find_package(OpenSSL)
endif()

# inet.c and inet.cpp are the same code: keep only the C++ variant.
# NetCommon.cpp is the Arduino-only closeSocket() implementation; on desktop
# closeSocket is a macro for close() and compiling it makes close() recurse forever.
function(live555_library name dir)
  file(GLOB srcs CONFIGURE_DEPENDS ${dir}/*.cpp ${dir}/*.c)
  list(FILTER srcs EXCLUDE REGEX "/(inet\\.c|NetCommon\\.cpp)$")
  add_library(${name} STATIC ${srcs})
  # the original build lets every library see the headers of all the others
  target_include_directories(${name} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/${dir}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/UsageEnvironment/include
    ${CMAKE_CURRENT_SOURCE_DIR}/groupsock/include
    ${CMAKE_CURRENT_SOURCE_DIR}/BasicUsageEnvironment/include
    ${CMAKE_CURRENT_SOURCE_DIR}/liveMedia/include)
  target_compile_definitions(${name} PUBLIC ${LIVE555_DEFINES})
  target_compile_options(${name} PRIVATE -Wall)
endfunction()

live555_library(UsageEnvironment      UsageEnvironment)
live555_library(groupsock             groupsock)
live555_library(BasicUsageEnvironment BasicUsageEnvironment)
live555_library(liveMedia             liveMedia)

target_link_libraries(groupsock PUBLIC UsageEnvironment)
target_link_libraries(BasicUsageEnvironment PUBLIC UsageEnvironment)
target_link_libraries(liveMedia PUBLIC groupsock BasicUsageEnvironment UsageEnvironment)
if(OpenSSL_FOUND)
  target_link_libraries(liveMedia PUBLIC OpenSSL::SSL OpenSSL::Crypto)
else()
  target_compile_definitions(liveMedia PUBLIC NO_OPENSSL=1)
endif()

# convenience target for consumers: target_link_libraries(x PRIVATE live555::live555)
add_library(live555 INTERFACE)
target_link_libraries(live555 INTERFACE liveMedia)
add_library(live555::live555 ALIAS live555)

function(live555_programs dir)
  foreach(src ${ARGN})
    get_filename_component(exe ${src} NAME_WE)
    add_executable(${exe} ${dir}/${src} ${LIVE555_HELPER_SOURCES})
    target_link_libraries(${exe} PRIVATE live555)
  endforeach()
endfunction()

if(LIVE555_BUILD_TESTPROGS)
  set(LIVE555_HELPER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/testProgs/announceURL.cpp)
  file(GLOB tp CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/testProgs testProgs/*.cpp)
  # helper sources that are not programs
  list(FILTER tp EXCLUDE REGEX "^(announceURL|playCommon|testGSMEncoder|testGSMStreamer)\\.cpp$")
  live555_programs(testProgs ${tp})
  # programs that need extra sources
  target_sources(openRTSP PRIVATE testProgs/playCommon.cpp)
  target_sources(playSIP  PRIVATE testProgs/playCommon.cpp)
  # testGSMStreamer needs libgsm: Makefile target "extra" only
endif()

if(LIVE555_BUILD_SERVERS)
  add_executable(live555MediaServer mediaServer/live555MediaServer.cpp mediaServer/DynamicRTSPServer.cpp)
  target_link_libraries(live555MediaServer PRIVATE live555)
  add_executable(live555ProxyServer proxyServer/live555ProxyServer.cpp)
  target_link_libraries(live555ProxyServer PRIVATE live555)
  add_executable(live555HLSProxy hlsProxy/live555HLSProxy.cpp)
  target_link_libraries(live555HLSProxy PRIVATE live555)
endif()

include(CTest)

# Loopback test: serve a generated WAV file via RTSP and fetch it with openRTSP
if(BUILD_TESTING AND LIVE555_BUILD_TESTPROGS AND LIVE555_BUILD_SERVERS)
  add_test(NAME rtsp_loopback
    COMMAND ${CMAKE_COMMAND}
      -DSERVER=$<TARGET_FILE:live555MediaServer> -DCLIENT=$<TARGET_FILE:openRTSP>
      -DWORKDIR=${CMAKE_BINARY_DIR}/rtsp_loopback
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtsp_loopback.cmake)
endif()
