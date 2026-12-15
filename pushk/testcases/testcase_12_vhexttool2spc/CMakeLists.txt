cmake_minimum_required(VERSION 3.16)
project(testcase_12_vhexttool2spc LANGUAGES CXX)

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
add_library(vhexttool2spc STATIC
  ${MODS_DIR}/tools/vhexttool2spc/vhexttool2spc.cpp
  ${MODS_DIR}/tools/exttools/exttools.cpp
  ${MODS_DIR}/tools/exttoolspath/exttoolspath.cpp
)

target_include_directories(vhexttool2spc PUBLIC
  ${MODS_DIR}
  ${EXTMODS_DIR}
  ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhexttool2spc PUBLIC VHPLATFORM_PC)
target_link_libraries(vhexttool2spc PUBLIC vhlib_platform vhlib_fsys)

add_executable(TestVHExtTool2Spc test_vhexttool2spc.cpp)

# Тест использует собранную утилиту из extapps/_build и файл из data/:
# пути передаются из CMake, в исходниках глобальных путей нет.
target_compile_definitions(TestVHExtTool2Spc PRIVATE
  SPC_TOOLS_DIR="${ROOT_DIR}/extapps/_build/pushk2pre2spc"
  SPC_DATA_FILE="${ROOT_DIR}/data/cells/example7.cells"
  SPC_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(TestVHExtTool2Spc PRIVATE vhexttool2spc)

enable_testing()
add_test(NAME TestVHExtTool2Spc COMMAND TestVHExtTool2Spc)
