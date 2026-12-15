cmake_minimum_required(VERSION 3.15)
project(testcase_06_exttoolspath LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)

set(ROOT_DIR    ${CMAKE_SOURCE_DIR}/../..)
set(MODS_DIR    ${ROOT_DIR}/src/mods)
set(EXTMODS_DIR ${ROOT_DIR}/src/extmods)

# Build external dependencies
add_subdirectory(${EXTMODS_DIR}/vhlibplatform ${CMAKE_BINARY_DIR}/vhlibplatform)

# Класс под тестом (реальные исходники проекта)
add_library(vhexttoolspath STATIC
  ${MODS_DIR}/tools/exttoolspath/exttoolspath.cpp
)

target_include_directories(vhexttoolspath PUBLIC
  ${MODS_DIR}
  ${MODS_DIR}/tools/exttoolspath
  ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhexttoolspath PUBLIC VHPLATFORM_PC)
target_link_libraries(vhexttoolspath PUBLIC vhlib_platform)

add_executable(TestVHExtToolSpath test_vhexttoolspath.cpp)
target_link_libraries(TestVHExtToolSpath PRIVATE vhexttoolspath)

enable_testing()
add_test(NAME TestVHExtToolSpath COMMAND TestVHExtToolSpath)
