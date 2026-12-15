cmake_minimum_required(VERSION 3.16)
project(testcase_02_crc16 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(ROOT_DIR    ${CMAKE_SOURCE_DIR}/../..)
set(MODS_DIR    ${ROOT_DIR}/src/mods)
set(EXTMODS_DIR ${ROOT_DIR}/src/extmods)

# Unit-тесты субмодуля vhlibmetacrc в сборку тесткейса не включаем
set(BUILD_TESTING OFF)

add_subdirectory(${EXTMODS_DIR}/vhlibplatform  ${CMAKE_BINARY_DIR}/vhlibplatform)
add_subdirectory(${EXTMODS_DIR}/vhlibbitptr    ${CMAKE_BINARY_DIR}/vhlibbitptr)
add_subdirectory(${EXTMODS_DIR}/vhlibtimerstamp ${CMAKE_BINARY_DIR}/vhlibtimerstamp)
add_subdirectory(${EXTMODS_DIR}/vhlibmetacrc   ${CMAKE_BINARY_DIR}/vhlibmetacrc)

target_compile_definitions(vhlib_timerstamp PRIVATE VHPLATFORM_PC)

# Core проекта: глобальный dbg + методы DBG + параметры (sInParams).
add_library(testcase_02_core STATIC
  ${MODS_DIR}/dbg/globaldbg.cpp
  ${MODS_DIR}/dbg/pack81dbg.cpp
  ${MODS_DIR}/structs/structinparams.cpp
)

target_include_directories(testcase_02_core PUBLIC
  ${MODS_DIR}
  ${MODS_DIR}/dbg
  ${MODS_DIR}/keys
  ${MODS_DIR}/rangeslist
  ${MODS_DIR}/reps
  ${MODS_DIR}/container
)

target_compile_definitions(testcase_02_core PUBLIC VHPLATFORM_PC)
target_link_libraries(testcase_02_core PUBLIC vhlib_platform vhlib_bitptr)

add_executable(testcase_02_crc16 testcase_02_crc16.cpp)
target_link_libraries(testcase_02_crc16 PRIVATE
  testcase_02_core
  vhlib_timerstamp
  vhlib_metacrc
)

enable_testing()
add_test(NAME testcase_02_crc16 COMMAND testcase_02_crc16)