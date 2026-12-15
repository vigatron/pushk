cmake_minimum_required(VERSION 3.16)
project(testcase_15_vhexttool5xsvf LANGUAGES CXX)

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
add_library(vhexttool5xsvf STATIC
  ${MODS_DIR}/tools/vhexttool5xsvf/vhexttool5xsvf.cpp
  ${MODS_DIR}/tools/exttools/exttools.cpp
  ${MODS_DIR}/tools/exttoolspath/exttoolspath.cpp
)

target_include_directories(vhexttool5xsvf PUBLIC
  ${MODS_DIR}
  ${EXTMODS_DIR}
  ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhexttool5xsvf PUBLIC VHPLATFORM_PC)
target_link_libraries(vhexttool5xsvf PUBLIC vhlib_platform vhlib_fsys)

add_executable(TestVHExtTool5XSVF test_vhexttool5xsvf.cpp)

# Тест использует собранную утилиту из extapps/_build и файлы из data/:
# пути передаются из CMake, в исходниках глобальных путей нет.
target_compile_definitions(TestVHExtTool5XSVF PRIVATE
  XSVF_TOOLS_DIR="${ROOT_DIR}/extapps/_build/pushk2pre5xsvf"
  XSVF_FPGA_DIR="${ROOT_DIR}/data/fpga"
  XSVF_BAD_FILE="${ROOT_DIR}/data/zx/example1.scr"
  XSVF_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(TestVHExtTool5XSVF PRIVATE vhexttool5xsvf)

enable_testing()
add_test(NAME TestVHExtTool5XSVF COMMAND TestVHExtTool5XSVF)
