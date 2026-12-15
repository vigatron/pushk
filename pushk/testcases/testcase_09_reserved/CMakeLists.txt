cmake_minimum_required(VERSION 3.16)
project(testcase_09_reserved LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Reserved stub: тест зарезервирован, проверки не выполняются.
add_executable(testcase_09_reserved testcase_09_reserved.cpp)

enable_testing()
add_test(NAME testcase_09_reserved COMMAND testcase_09_reserved)
