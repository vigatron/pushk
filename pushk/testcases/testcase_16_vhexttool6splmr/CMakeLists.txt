cmake_minimum_required(VERSION 3.16)
project(testcase_16_vhexttool6splmr LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ROOT_DIR    ${CMAKE_SOURCE_DIR}/../..)
set(MODS_DIR    ${ROOT_DIR}/src/mods)
set(EXTMODS_DIR ${ROOT_DIR}/src/extmods)

# Build external dependencies
add_subdirectory(${EXTMODS_DIR}/vhlibplatform ${CMAKE_BINARY_DIR}/vhlibplatform)
add_subdirectory(${EXTMODS_DIR}/vhlibfsys     ${CMAKE_BINARY_DIR}/vhlibfsys)

# Класс под тестом и его зависимости (реальные исходники проекта)
add_library(vhexttool6splmr STATIC
  ${MODS_DIR}/tools/vhexttool6splmr/vhexttool6splmr.cpp
  ${MODS_DIR}/tools/exttools/exttools.cpp
  ${MODS_DIR}/tools/exttoolspath/exttoolspath.cpp
)

target_include_directories(vhexttool6splmr PUBLIC
  ${MODS_DIR}
  ${EXTMODS_DIR}
  ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhexttool6splmr PUBLIC VHPLATFORM_PC)
target_link_libraries(vhexttool6splmr PUBLIC vhlib_platform vhlib_fsys)

add_executable(TestVHExtTool6Splmr test_vhexttool6splmr.cpp)

# Тест использует собранную утилиту из extapps/_build и файлы из data/:
# пути передаются из CMake, в исходниках глобальных путей нет.
target_compile_definitions(TestVHExtTool6Splmr PRIVATE
  SPLMR_TOOLS_DIR="${ROOT_DIR}/extapps/_build/pushk2pre6splmr"
  SPLMR_ZX_DIR="${ROOT_DIR}/data/zx"
  SPLMR_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(TestVHExtTool6Splmr PRIVATE vhexttool6splmr)

enable_testing()
add_test(NAME TestVHExtTool6Splmr COMMAND TestVHExtTool6Splmr)
