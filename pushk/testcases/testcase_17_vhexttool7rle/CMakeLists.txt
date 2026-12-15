cmake_minimum_required(VERSION 3.16)
project(testcase_17_vhexttool7rle LANGUAGES CXX)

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
add_library(vhexttool7rle STATIC
  ${MODS_DIR}/tools/vhexttool7rle/vhexttool7rle.cpp
  ${MODS_DIR}/tools/exttools/exttools.cpp
  ${MODS_DIR}/tools/exttoolspath/exttoolspath.cpp
)

target_include_directories(vhexttool7rle PUBLIC
  ${MODS_DIR}
  ${EXTMODS_DIR}
  ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhexttool7rle PUBLIC VHPLATFORM_PC)
target_link_libraries(vhexttool7rle PUBLIC vhlib_platform vhlib_fsys)

add_executable(TestVHExtTool7RLE test_vhexttool7rle.cpp)

# Тест использует собранную утилиту из extapps/_build и файлы из data/:
# пути передаются из CMake, в исходниках глобальных путей нет.
target_compile_definitions(TestVHExtTool7RLE PRIVATE
  RLE_TOOLS_DIR="${ROOT_DIR}/extapps/_build/pushk2pre7rle"
  RLE_CELLS_FILE="${ROOT_DIR}/data/cells/example7.cells"
  RLE_ZX_FILE="${ROOT_DIR}/data/zx/example1.scr"
  RLE_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(TestVHExtTool7RLE PRIVATE vhexttool7rle)

enable_testing()
add_test(NAME TestVHExtTool7RLE COMMAND TestVHExtTool7RLE)
