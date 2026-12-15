cmake_minimum_required(VERSION 3.16)
project(testcase_01_bitstream LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(EXTMODS_DIR ${CMAKE_SOURCE_DIR}/../../src/extmods)
add_subdirectory(${EXTMODS_DIR}/vhlibplatform ${CMAKE_BINARY_DIR}/vhlibplatform)
add_subdirectory(${EXTMODS_DIR}/vhlibbitptr  ${CMAKE_BINARY_DIR}/vhlibbitptr)

add_executable(testcase_01_bitstream testcase_01_bitstream.cpp)
target_compile_definitions(testcase_01_bitstream PRIVATE VHPLATFORM_PC)
target_link_libraries(testcase_01_bitstream PRIVATE vhlib_bitptr vhlib_platform)

enable_testing()
add_test(NAME testcase_01_bitstream COMMAND testcase_01_bitstream)