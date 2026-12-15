cmake_minimum_required(VERSION 3.15)
project(testcase_05_pipeline LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)

set(ROOT_DIR   ${CMAKE_SOURCE_DIR}/../..)
set(MODS_DIR   ${ROOT_DIR}/src/mods)
set(EXTMODS_DIR ${ROOT_DIR}/src/extmods)

# Build external dependencies
add_subdirectory(${EXTMODS_DIR}/vhlibplatform ${CMAKE_BINARY_DIR}/vhlibplatform)

# Build the pipeline library from actual project sources
add_library(vhpack81pipeline STATIC
    ${MODS_DIR}/vhpushk2/vhpack81pipeline/vhpack81pipeline.cpp
)

target_include_directories(vhpack81pipeline PUBLIC
    ${MODS_DIR}
    ${MODS_DIR}/vhpushk2/vhpack81pipeline
    ${EXTMODS_DIR}/vhlibplatform/src
)

target_compile_definitions(vhpack81pipeline PUBLIC VHPLATFORM_PC)
target_link_libraries(vhpack81pipeline PUBLIC vhlib_platform)

# Test executable
add_executable(TestVHPack81Pipeline test_vhpack81pipeline.cpp)
target_include_directories(TestVHPack81Pipeline PRIVATE ${MODS_DIR}/vhpushk2/vhpack81pipeline)
target_link_libraries(TestVHPack81Pipeline PRIVATE vhpack81pipeline)

enable_testing()
add_test(NAME TestVHPack81Pipeline COMMAND TestVHPack81Pipeline)