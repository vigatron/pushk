cmake_minimum_required(VERSION 3.15)
project(testcase_03_rangeslist LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Библиотека только из нужных файлов (используем реальные пути в проекте)
add_library(vhranges STATIC
  ${CMAKE_SOURCE_DIR}/../../src/mods/rangeslist/pack81range.hpp
  ${CMAKE_SOURCE_DIR}/../../src/mods/rangeslist/pack81rangeslist.hpp
  ${CMAKE_SOURCE_DIR}/../../src/mods/rangeslist/pack81rangeslist.cpp
#   ${CMAKE_SOURCE_DIR}/../../src/mods/dbg/dbgclasses.hpp
#   ${CMAKE_SOURCE_DIR}/../../src/mods/dbg/dbgclasses.cpp
)

# Указываем include директории, чтобы заголовки находили друг друга
target_include_directories(vhranges PUBLIC
  ${CMAKE_SOURCE_DIR}/../../src/mods/rangeslist
)

add_executable(TestVHRanges test_vhrangeslist.cpp)
target_include_directories(TestVHRanges PRIVATE ${CMAKE_SOURCE_DIR}/../../src/mods/rangeslist)
target_link_libraries(TestVHRanges PRIVATE vhranges)

enable_testing()
add_test(NAME TestVHRanges COMMAND TestVHRanges)
