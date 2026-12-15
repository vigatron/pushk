cmake_minimum_required(VERSION 3.16)
project(testcase_07_crc32 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(ROOT_DIR   ${CMAKE_SOURCE_DIR}/../..)
set(MODS_DIR   ${ROOT_DIR}/src/mods)

# Build the CRC32 library from actual project sources
add_library(vhpack81crc32 STATIC
    ${MODS_DIR}/vhpushk2/vhpack81crc32/vhpack81crc32.cpp
)

target_include_directories(vhpack81crc32 PUBLIC
    ${MODS_DIR}
    ${MODS_DIR}/vhpushk2/vhpack81crc32
)

# Test executable
add_executable(TestVHPack81CRC32 test_vhpack81crc32.cpp)
target_include_directories(TestVHPack81CRC32 PRIVATE ${MODS_DIR}/vhpushk2/vhpack81crc32)
target_link_libraries(TestVHPack81CRC32 PRIVATE vhpack81crc32)

enable_testing()
add_test(NAME TestVHPack81CRC32 COMMAND TestVHPack81CRC32)
