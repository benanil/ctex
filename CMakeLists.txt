cmake_minimum_required(VERSION 3.15) # 3.15+ leaves /W3 out of the MSVC defaults
project(ctex C CXX)

# tests only, ctex.h itself needs no build step
enable_testing()
set(CTEX_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/deps/ffc)

if(MSVC)
    set(CTEX_WARNINGS /W4)
else()
    set(CTEX_WARNINGS -Wall -Wextra -pedantic)
endif()

add_executable(ctex_test tests/ctex_test.c)
add_executable(ctex_static_check tests/static_check.c)
add_executable(ctex_cpp_check tests/compile_check.cpp)
foreach(target ctex_test ctex_static_check ctex_cpp_check)
    target_include_directories(${target} PRIVATE ${CTEX_INCLUDES})
    target_compile_options(${target} PRIVATE ${CTEX_WARNINGS})
    add_test(NAME ${target} COMMAND ${target})
endforeach()
set_target_properties(ctex_test ctex_static_check PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
set_target_properties(ctex_cpp_check PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
