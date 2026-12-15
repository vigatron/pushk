cmake_minimum_required(VERSION 3.15)
project(testcase_04_dbgclasses LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)

# Как и в корневом CMakeLists.txt: unit-тесты vhlibmetacrc в сборку теста не включаем.
set(BUILD_TESTING OFF)

set(ROOT_DIR    ${CMAKE_SOURCE_DIR}/../..)
set(MODS_DIR    ${ROOT_DIR}/src/mods)
set(EXTMODS_DIR ${ROOT_DIR}/src/extmods)

# Внешние библиотеки подключаем готовыми таргетами проекта, а не ручным
# перечислением их .cpp (так список источников не расходится с рефакторингами
# extmods и корневого проекта).
add_subdirectory(${EXTMODS_DIR}/vhlibplatform  ${CMAKE_BINARY_DIR}/vhlibplatform)
add_subdirectory(${EXTMODS_DIR}/vhlibbitptr    ${CMAKE_BINARY_DIR}/vhlibbitptr)
add_subdirectory(${EXTMODS_DIR}/vhlibmetacrc   ${CMAKE_BINARY_DIR}/vhlibmetacrc)
add_subdirectory(${EXTMODS_DIR}/vhlibtimerstamp ${CMAKE_BINARY_DIR}/vhlibtimerstamp)
target_compile_definitions(vhlib_timerstamp PRIVATE VHPLATFORM_PC)

# Библиотека логов: тот же список источников, что VHLIB_LOG_SOURCES
# в корневом CMakeLists.txt (logfolders удалён рефакторингом e5ed5ec).
set(VHLIB_LOG_SOURCES
  ${MODS_DIR}/log/logmisc.cpp
  ${MODS_DIR}/log/logblock/logblock.cpp
  ${MODS_DIR}/log/logkey/logkey.cpp
  ${MODS_DIR}/log/logkeyslist/logkeyslist.cpp
  ${MODS_DIR}/log/logratetbl/logratetbl.cpp
  ${MODS_DIR}/log/logreps/logrepsarray.cpp
)

add_library(vhlib_log STATIC ${VHLIB_LOG_SOURCES})

target_include_directories(vhlib_log PUBLIC
    ${MODS_DIR}/log
    ${MODS_DIR}/log/logkey
    ${MODS_DIR}/log/logkeyslist
    ${MODS_DIR}/log/logblock
    ${MODS_DIR}/log/logreps
    ${MODS_DIR}/log/logratetbl
    ${MODS_DIR}
    ${MODS_DIR}/rangeslist
)

target_link_libraries(vhlib_log PUBLIC
    vhlib_platform
    vhlib_bitptr
)

# Библиотека из реальных исходников проекта (core, без прикладного слоя).
# dbgclasses.cpp тянет DBG/ГЛОБАЛ/диапазоны/логи/рейтинги/окно, поэтому
# в тест включён весь необходимый граф зависимостей проекта;
# зависимости extmods приходят через таргеты выше.
add_library(dbgclasses STATIC
  ${MODS_DIR}/dbg/dbgclasses.cpp
  ${MODS_DIR}/dbg/globaldbg.cpp
  ${MODS_DIR}/dbg/pack81dbg.cpp
  ${MODS_DIR}/rangeslist/pack81rangeslist.cpp
  ${MODS_DIR}/reps/pack81repsc.cpp
  ${MODS_DIR}/keys/pack81keysdb.cpp
  ${MODS_DIR}/ratings/pack81ratings.cpp
  ${MODS_DIR}/sldwnd/sldwnd.cpp
  ${MODS_DIR}/structs/structinparams.cpp
)

# Include-директории, чтобы заголовки находили друг друга.
# Include-директории extmods приходят через PUBLIC-зависимости ниже.
target_include_directories(dbgclasses PUBLIC
    ${MODS_DIR}
    ${MODS_DIR}/dbg
    ${MODS_DIR}/rangeslist
    ${MODS_DIR}/reps
    ${MODS_DIR}/keys
    ${MODS_DIR}/container
    ${MODS_DIR}/ratings
    ${MODS_DIR}/sldwnd
    ${MODS_DIR}/huff
    ${MODS_DIR}/rle
)

target_link_libraries(dbgclasses PUBLIC
    vhlib_log
    vhlib_platform
    vhlib_bitptr
    vhlib_metacrc
    vhlib_timerstamp
)

target_compile_definitions(dbgclasses PUBLIC VHPLATFORM_PC)

add_executable(TestDBGClasses test_dbgclasses.cpp)
target_include_directories(TestDBGClasses PRIVATE ${MODS_DIR}/dbg)
target_link_libraries(TestDBGClasses PRIVATE dbgclasses)

enable_testing()
add_test(NAME TestDBGClasses COMMAND TestDBGClasses)
