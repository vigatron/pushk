cmake_minimum_required(VERSION 3.16)
project(testcase_14_vhexttool4bf16 LANGUAGES CXX)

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
add_library(vhexttool4bf16 STATIC
  ${MODS_DIR}/tools/vhexttool4bf16/vhexttool4bf16.cpp
  ${MODS_DIR}/tools/exttools/exttools.cpp
  ${MODS_DIR}/tools/exttoolspath/exttoolspath.cpp
)

target_include_directories(vhexttool4bf16 PUBLIC
  ${MODS_DIR}
  ${EXTMODS_DIR}
  ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhexttool4bf16 PUBLIC VHPLATFORM_PC)
target_link_libraries(vhexttool4bf16 PUBLIC vhlib_platform vhlib_fsys)

add_executable(TestVHExtTool4BF16 test_vhexttool4bf16.cpp)

# Тест использует собранную утилиту из extapps/_build и файлы из data/:
# пути передаются из CMake, в исходниках глобальных путей нет.
target_compile_definitions(TestVHExtTool4BF16 PRIVATE
  BF16_TOOLS_DIR="${ROOT_DIR}/extapps/_build/pushk2pre4bf16"
  BF16_VECTORS_DIR="${ROOT_DIR}/data/vectors"
  BF16_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(TestVHExtTool4BF16 PRIVATE vhexttool4bf16)

enable_testing()
add_test(NAME TestVHExtTool4BF16 COMMAND TestVHExtTool4BF16)
