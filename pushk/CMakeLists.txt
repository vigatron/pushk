cmake_minimum_required(VERSION 3.16)

project(pushk2 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)

# 1. Создаем опцию (по умолчанию OFF, чтобы не замедлять релизные сборки)
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

# Unit-тесты субмодулей (vhlibmetacrc) в основную сборку не включаем.
# Обычная переменная (а не option), чтобы значение не зависело от кэша build/.
set(BUILD_TESTING OFF)


# Подключаем папку с субмодулем
add_subdirectory(src/extmods/vhlibplatform)

# Подключаем папку с субмодулем
add_subdirectory(src/extmods/vhlibfsys)

# Подключаем папку с субмодулем
add_subdirectory(src/extmods/vhlibargs)

# Подключаем папку с субмодулем
add_subdirectory(src/extmods/vhlibmetacrc)

# Подключаем папку с субмодулем
add_subdirectory(src/extmods/vhlibbitptr)

# Подключаем папку с субмодулем
add_subdirectory(src/extmods/vhlibtimerstamp)
target_compile_definitions(vhlib_timerstamp PRIVATE VHPLATFORM_PC)


# === Static Lib: VHLIB_LOG ===
set(VHLIB_LOG_SOURCES
    src/mods/log/logmisc.cpp
    src/mods/log/logblock/logblock.cpp
    src/mods/log/logkey/logkey.cpp
    src/mods/log/logkeyslist/logkeyslist.cpp
    src/mods/log/logratetbl/logratetbl.cpp
    src/mods/log/logreps/logrepsarray.cpp
)

#
add_library(vhlib_log STATIC
    ${VHLIB_LOG_SOURCES}
)

#
target_include_directories(vhlib_log PUBLIC

    src/mods/log
    src/mods/log/logkey
    src/mods/log/logkeyslist
    src/mods/log/logblock
    src/mods/log/logreps
    src/mods/log/logratetbl

    src/mods
    src/mods/rangeslist

)

#
target_link_libraries(vhlib_log
    PRIVATE 
    vhlib_platform
    vhlib_bitptr
)

# === Sources: executable pushk2 ===
# src/mods/log собирается отдельной библиотекой vhlib_log (см. блок выше)
set(VH_SOURCES
    # src/mods/*
    src/mods/dbg/dbgclasses.cpp
    src/mods/dbg/globaldbg.cpp
    src/mods/dbg/pack81dbg.cpp
    src/mods/huff/pack81huff.cpp
    src/mods/keys/pack81keysdb.cpp
    src/mods/lidxgidx/lidxgidx.cpp
    src/mods/rangeslist/pack81rangeslist.cpp
    src/mods/ratings/pack81ratings.cpp
    src/mods/reps/pack81repsc.cpp
    src/mods/sldwnd/sldwnd.cpp

    # src/mods/tools
    src/mods/tools/exttools/exttools.cpp
    src/mods/tools/exttoolspath/exttoolspath.cpp
    src/mods/tools/vhexttoolscan/vhexttoolscan.cpp
    src/mods/tools/vhexttooltree/vhexttooltree.cpp
    src/mods/tools/vhexttool1move/vhexttool1move.cpp
    src/mods/tools/vhexttool2spc/vhexttool2spc.cpp
    src/mods/tools/vhexttool3rdrop/vhexttool3rdrop.cpp
    src/mods/tools/vhexttool4bf16/vhexttool4bf16.cpp
    src/mods/tools/vhexttool5xsvf/vhexttool5xsvf.cpp
    src/mods/tools/vhexttool6splmr/vhexttool6splmr.cpp
    src/mods/tools/vhexttool7rle/vhexttool7rle.cpp

    # src/mods
    src/mods/outstream/outstream.cpp

    # src/mods/pck81mgr (split by stages)
    src/mods/pck81mgr/pck81mgr.cpp
    src/mods/pck81mgr/pck81mgr_globalkeys.cpp
    src/mods/pck81mgr/pck81mgr_midscan.cpp
    src/mods/pck81mgr/pck81mgr_container.cpp
    src/mods/pck81mgr/pck81mgr_localpack.cpp

    # src/mods/structs
    src/mods/structs/structinparams.cpp

    # src
    src/main.cpp
)

#
set(VH_SOURCES_PUSHK2
    src/mods/vhpack81inbitstream/vhpack81inbitstream.cpp
    src/mods/vhpushk2/vhpack81track/vhpack81track.cpp
    src/mods/vhpushk2/vhpack81inspector/vhpack81inspector.cpp
    src/mods/vhpushk2/vhpack81operator/vhpack81operator.cpp
    src/mods/vhpushk2/vhpack81restore/vhpack81restore.cpp
    src/mods/vhpushk2/vhpushk2.cpp
    src/mods/vhpushk2/components/vhpushk2_cliconfig.cpp
    src/mods/vhpushk2/components/vhpushk2_statistics.cpp
    src/mods/vhpushk2/cli/vhpushk2cli.cpp
    src/mods/vhpushk2/vhpack81pipeline/vhpack81pipeline.cpp
    src/mods/vhpushk2/vhpack81crc32/vhpack81crc32.cpp
)

#
add_executable(${PROJECT_NAME}
    ${VH_SOURCES}
    ${VH_SOURCES_PUSHK2}
)

#
target_include_directories(${PROJECT_NAME} PUBLIC

    src

    src/mods/rangeslist
    src/mods/keys
    src/mods/sldwnd
    src/mods/reps
    src/mods/huff
    src/mods/rle
    src/mods/container
    src/mods/ratings
    src/mods/dbg
    src/mods/vhpushk2/vhpack81pipeline

    src/mods

    src/extmods

)


# 2. Если опция включена, добавляем флаги компилятора и линкера
if(ENABLE_ASAN)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        # Флаги для компиляции и линковки (таргет-ориентированный подход)
        target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=address -fno-omit-frame-pointer -g)
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address)
        
        message(STATUS "AddressSanitizer is ENABLED for ${PROJECT_NAME}")
    else()
        message(WARNING "AddressSanitizer is only supported for GCC/Clang in this setup")
    endif()
endif()


# Defines
target_compile_definitions(${PROJECT_NAME} PRIVATE
    # CFG_DISABLE_CRC_CACHE=1
    VHPLATFORM_PC
)


# Привязываем библиотеку к вашему таргету (например, MyProject)
target_link_libraries(${PROJECT_NAME} 
    PRIVATE 
    vhlib_platform
    vhlib_fsys
    vhlib_args
    vhlib_bitptr
    vhlib_metacrc
    vhlib_timerstamp
    vhlib_log
)
