cmake_minimum_required(VERSION 3.24)
project(filc_qtdeclarative_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
foreach(build_dir IN ITEMS QTBASE_BUILD_DIR QTDECLARATIVE_BUILD_DIR)
    if(${build_dir})
        list(PREPEND CMAKE_FIND_ROOT_PATH "${${build_dir}}")
        list(PREPEND CMAKE_PREFIX_PATH "${${build_dir}}")
    endif()
endforeach()
if(QTDECLARATIVE_BUILD_DIR)
    list(PREPEND QT_ADDITIONAL_PACKAGES_PREFIX_PATH "${QTDECLARATIVE_BUILD_DIR}")
endif()

find_package(Qt6 6.12.1 EXACT REQUIRED COMPONENTS Core Qml)

enable_testing()
add_executable(tst_jsvalues jsvalues.cpp)
target_link_libraries(tst_jsvalues PRIVATE Qt6::Qml)
add_test(NAME qtdeclarative.jsvalues COMMAND tst_jsvalues)

add_executable(tst_qmlbinding qmlbinding.cpp)
target_link_libraries(tst_qmlbinding PRIVATE Qt6::Qml)
add_test(NAME qtdeclarative.qmlbinding COMMAND tst_qmlbinding)
