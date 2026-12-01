cmake_minimum_required(VERSION 3.5)
project(MyQtProject CXX)

# set(CMAKE_BUILD_TYPE "Release")
# set(CMAKE_BUILD_TYPE "MinSizeRel")

set(PRJNAME unpackv81)


include_directories(
	mods
	misc 
	misc/fsystem
	misc/memblk
	)

file( GLOB_RECURSE source_list_mods 
    src/*.cpp  src/*.hpp
    mods/*.cpp mods/*.hpp
    misc/*.cpp misc/*.hpp
	misc/fsystem/*
	misc/memblk/*
	)

add_executable(${PRJNAME} ${source_list_mods} )

add_custom_command(TARGET ${PRJNAME} POST_BUILD COMMAND cp -r "${CMAKE_SOURCE_DIR}/data"     "/tmp/ramdisk/${PRJNAME}" )
# add_custom_command(TARGET ${PRJNAME} POST_BUILD COMMAND cp "${PROJECT_BINARY_DIR}/${PRJNAME}" "$ENV{HOME}/bin/${PRJNAME}" )
