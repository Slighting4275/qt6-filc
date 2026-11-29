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

option(QT_FILC_TEST_QML_AOT "Test an application compiled with qmlcachegen" OFF)
if(QT_FILC_TEST_QML_AOT)
    qt_standard_project_setup(REQUIRES 6.12)
    qt_add_executable(tst_aotbinding aotbinding.cpp)
    # The test feeds QML to qmlcachegen to check its generated C++.
    set(aot_fixture "${CMAKE_CURRENT_BINARY_DIR}/AotRecord.qml")
    file(CONFIGURE OUTPUT "${aot_fixture}" CONTENT [=[
import QtQml

QtObject {
    property int inputValue: 21
    readonly property int outputValue: doubleValue(inputValue)

    function doubleValue(value: int): int {
        return value * 2
    }
}
]=] @ONLY)
    set_source_files_properties("${aot_fixture}" PROPERTIES QT_RESOURCE_ALIAS AotRecord.qml)
    qt_add_qml_module(tst_aotbinding URI FilcAot VERSION 1.0 QML_FILES "${aot_fixture}")
    target_link_libraries(tst_aotbinding PRIVATE Qt6::Qml)
    add_test(NAME qtdeclarative.aotbinding COMMAND tst_aotbinding)
    add_executable(tst_aotcodegen aotcodegen.cpp)
    target_link_libraries(tst_aotcodegen PRIVATE Qt6::Core)
    add_test(NAME qtdeclarative.aotcodegen COMMAND tst_aotcodegen
        "$<TARGET_PROPERTY:tst_aotbinding,QT_QML_MODULE_AOTSTATS_FILES>")
    if(QTDECLARATIVE_BUILD_DIR)
        set_property(TEST qtdeclarative.aotbinding PROPERTY ENVIRONMENT
            "QML_IMPORT_PATH=${QTDECLARATIVE_BUILD_DIR}/qml")
    endif()
endif()

option(QT_FILC_TEST_QUICK "Test the installed or built Qt Quick module" OFF)
if(QT_FILC_TEST_QUICK)
    find_package(Qt6 6.12.1 EXACT REQUIRED COMPONENTS Quick)
    add_executable(tst_quickbehavior quickbehavior.cpp)
    target_link_libraries(tst_quickbehavior PRIVATE Qt6::Quick)
    add_test(NAME qtdeclarative.quickbehavior COMMAND tst_quickbehavior)
    set_property(TEST qtdeclarative.quickbehavior PROPERTY ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen" "QT_QUICK_BACKEND=software")
endif()

if(QTDECLARATIVE_BUILD_DIR)
    set_property(TEST qtdeclarative.qmlbinding PROPERTY ENVIRONMENT
        "QML_IMPORT_PATH=${QTDECLARATIVE_BUILD_DIR}/qml")
endif()
