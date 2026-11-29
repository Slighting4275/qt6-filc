cmake_minimum_required(VERSION 3.24)
project(filc_glx_test LANGUAGES C)

find_package(OpenGL REQUIRED)
find_package(X11 REQUIRED)
find_program(XVFB_RUN xvfb-run REQUIRED)

add_executable(glx-smoke main.c)
target_link_libraries(glx-smoke PRIVATE OpenGL::GL X11::X11)

enable_testing()
add_test(NAME glx.render COMMAND "${XVFB_RUN}" -a $<TARGET_FILE:glx-smoke>)

option(QT_FILC_TEST_QT_GLX "Test the Qt XCB GLX integration" OFF)
if(QT_FILC_TEST_QT_GLX)
    enable_language(CXX)
    find_package(Qt6 6.12.1 EXACT REQUIRED COMPONENTS Gui)
    add_executable(qt-glx-smoke qtglx.cpp)
    target_compile_features(qt-glx-smoke PRIVATE cxx_std_20)
    target_link_libraries(qt-glx-smoke PRIVATE Qt6::Gui)
    add_test(NAME glx.qt_render COMMAND "${XVFB_RUN}" -a $<TARGET_FILE:qt-glx-smoke>)
    set_tests_properties(glx.qt_render PROPERTIES ENVIRONMENT
        "QT_QPA_PLATFORM=xcb;QT_XCB_GL_INTEGRATION=xcb_glx")
endif()
