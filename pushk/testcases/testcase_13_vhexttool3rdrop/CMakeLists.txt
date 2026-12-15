cmake_minimum_required(VERSION 3.16)
project(testcase_13_vhexttool3rdrop LANGUAGES CXX)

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
add_library(vhexttool3rdrop STATIC
  ${MODS_DIR}/tools/vhexttool3rdrop/vhexttool3rdrop.cpp
  ${MODS_DIR}/tools/exttools/exttools.cpp
  ${MODS_DIR}/tools/exttoolspath/exttoolspath.cpp
)

target_include_directories(vhexttool3rdrop PUBLIC
  ${MODS_DIR}
  ${EXTMODS_DIR}
  ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhexttool3rdrop PUBLIC VHPLATFORM_PC)
target_link_libraries(vhexttool3rdrop PUBLIC vhlib_platform vhlib_fsys)

add_executable(TestVHExtTool3RDrop test_vhexttool3rdrop.cpp)

# Тест использует собранную утилиту из extapps/_build и файл из data/:
# пути передаются из CMake, в исходниках глобальных путей нет.
target_compile_definitions(TestVHExtTool3RDrop PRIVATE
  RDROP_TOOLS_DIR="${ROOT_DIR}/extapps/_build/pushk2pre3rdrop"
  RDROP_DATA_FILE="${ROOT_DIR}/data/cells/example7.cells"
  RDROP_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(TestVHExtTool3RDrop PRIVATE vhexttool3rdrop)

enable_testing()
add_test(NAME TestVHExtTool3RDrop COMMAND TestVHExtTool3RDrop)
