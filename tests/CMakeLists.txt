cmake_minimum_required(VERSION 3.24)
project(filc_qtbase_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(QTBASE_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../build/qtbase-everywhere-src-6.12.1"
    CACHE PATH "Path to the QtBase source tree")
set(QTBASE_BUILD_DIR "" CACHE PATH "Optional QtBase build tree to test before installation")

if(QTBASE_BUILD_DIR)
    list(PREPEND CMAKE_FIND_ROOT_PATH "${QTBASE_BUILD_DIR}")
    list(PREPEND CMAKE_PREFIX_PATH "${QTBASE_BUILD_DIR}")
endif()

find_package(Qt6 6.12.1 EXACT REQUIRED COMPONENTS Core CorePrivate Test TestPrivate)

add_executable(tst_qproperty
    "${QTBASE_SOURCE_DIR}/tests/auto/corelib/kernel/qproperty/tst_qproperty.cpp")
target_link_libraries(tst_qproperty PRIVATE Qt6::CorePrivate Qt6::TestPrivate)

add_executable(tst_qversionnumber_storage versionnumber.cpp)
target_link_libraries(tst_qversionnumber_storage PRIVATE Qt6::Core)

enable_testing()
add_test(NAME qtbase.qproperty COMMAND tst_qproperty)
add_test(NAME qtbase.qversionnumber_storage COMMAND tst_qversionnumber_storage)
