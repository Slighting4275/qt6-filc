# Fil-C target toolchain for Qt and for applications that use the Fil-C Qt.
#
# Declaring a target system makes CMake treat this as a cross build, so Qt
# uses the host's moc/rcc/uic (QT_HOST_PATH, same Qt version) instead of
# building its own tools and running them under Fil-C.
#
# Override the locations with environment variables of the same name:
#   FILC_ROOT (/opt/fil), QT_FILC_PREFIX (/opt/qt6-filc),
#   QT_FILC_DEPS_PREFIX (/opt/synthshorts-filc-gtk4)
#   QT_FILC_DESKTOP_DEPS_PREFIX (optional Wayland, graphics, and printing dependencies)
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

foreach(var FILC_ROOT QT_FILC_PREFIX QT_FILC_DEPS_PREFIX QT_FILC_DESKTOP_DEPS_PREFIX)
    if(DEFINED ENV{${var}} AND NOT "$ENV{${var}}" STREQUAL "")
        set(${var} "$ENV{${var}}")
    endif()
endforeach()
if(NOT FILC_ROOT)
    set(FILC_ROOT /opt/fil)
endif()
if(NOT QT_FILC_PREFIX)
    set(QT_FILC_PREFIX /opt/qt6-filc)
endif()
if(NOT QT_FILC_DEPS_PREFIX)
    set(QT_FILC_DEPS_PREFIX /opt/synthshorts-filc-gtk4)
endif()

set(CMAKE_C_COMPILER ${FILC_ROOT}/bin/filcc)
set(CMAKE_CXX_COMPILER ${FILC_ROOT}/bin/fil++)
set(CMAKE_AR ${FILC_ROOT}/bin/ar)
set(CMAKE_RANLIB ${FILC_ROOT}/bin/ranlib)
set(CMAKE_NM ${FILC_ROOT}/bin/nm)

# The launcher runs on the Linux build machine using Fil-C. Compiler feature
# probes do not need the launcher because they do not produce Qt plugins.
get_property(_qt_filc_try_compile GLOBAL PROPERTY IN_TRY_COMPILE)
if(NOT _qt_filc_try_compile)
    set(_qt_filc_launcher "${CMAKE_BINARY_DIR}/CMakeFiles/link-qt-filc")
    set(_qt_filc_launcher_source "${CMAKE_CURRENT_LIST_DIR}/link-qt-filc.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_qt_filc_launcher_source}")
    if(NOT EXISTS "${_qt_filc_launcher}" OR "${_qt_filc_launcher_source}" IS_NEWER_THAN "${_qt_filc_launcher}")
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/CMakeFiles")
        execute_process(
            COMMAND "${CMAKE_C_COMPILER}" -std=c11 -O2 "${_qt_filc_launcher_source}" -o "${_qt_filc_launcher}.tmp"
            COMMAND_ERROR_IS_FATAL ANY
        )
        file(RENAME "${_qt_filc_launcher}.tmp" "${_qt_filc_launcher}")
    endif()
    if(NOT _qt_filc_launcher IN_LIST CMAKE_CXX_LINKER_LAUNCHER)
        list(PREPEND CMAKE_CXX_LINKER_LAUNCHER "${_qt_filc_launcher}" "${FILC_ROOT}/bin/objcopy")
    endif()
    unset(_qt_filc_launcher)
    unset(_qt_filc_launcher_source)
endif()
unset(_qt_filc_try_compile)

list(APPEND CMAKE_FIND_ROOT_PATH ${QT_FILC_PREFIX} ${QT_FILC_PREFIX}/qt6 ${QT_FILC_DEPS_PREFIX} ${FILC_ROOT})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(_qt_filc_pkg_dirs "${QT_FILC_PREFIX}/lib/pkgconfig:${QT_FILC_PREFIX}/share/pkgconfig:${QT_FILC_DEPS_PREFIX}/lib/pkgconfig:${QT_FILC_DEPS_PREFIX}/share/pkgconfig:${FILC_ROOT}/lib/pkgconfig")
set(_qt_filc_rpath "${QT_FILC_PREFIX}/lib:${QT_FILC_DEPS_PREFIX}/lib:${FILC_ROOT}/lib")
if(QT_FILC_DESKTOP_DEPS_PREFIX)
    list(PREPEND CMAKE_FIND_ROOT_PATH "${QT_FILC_DESKTOP_DEPS_PREFIX}")
    string(PREPEND _qt_filc_pkg_dirs "${QT_FILC_DESKTOP_DEPS_PREFIX}/lib/pkgconfig:${QT_FILC_DESKTOP_DEPS_PREFIX}/share/pkgconfig:")
    string(PREPEND _qt_filc_rpath "${QT_FILC_DESKTOP_DEPS_PREFIX}/lib:")
endif()
list(REMOVE_DUPLICATES CMAKE_FIND_ROOT_PATH)
set(ENV{PKG_CONFIG_LIBDIR} "${_qt_filc_pkg_dirs}")
set(ENV{PKG_CONFIG_SYSROOT_DIR} "")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,-rpath,${_qt_filc_rpath} -Wl,--no-keep-memory")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-Wl,-rpath,${_qt_filc_rpath} -Wl,--no-keep-memory")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${CMAKE_SHARED_LINKER_FLAGS_INIT}")
unset(_qt_filc_pkg_dirs)
unset(_qt_filc_rpath)

# Fil-C uses GNU ld.bfd and static Qt6 archives with debug info (~2 GB), so
# each link job can consume several GB of RAM. Serialize link jobs under Ninja
# so parallel builds (-jN) cannot exhaust system memory and trigger OOM kills.
if(NOT CMAKE_JOB_POOL_LINK)
    set(CMAKE_JOB_POOL_LINK "filc_link" CACHE STRING "Job pool for Fil-C link steps")
endif()
# CMake reads a toolchain file more than once per configure; add the pool
# only once, or Ninja stops with "duplicate pool".
get_property(_filc_pools GLOBAL PROPERTY JOB_POOLS)
if(CMAKE_JOB_POOL_LINK STREQUAL "filc_link" AND NOT "filc_link=1" IN_LIST _filc_pools)
    set_property(GLOBAL APPEND PROPERTY JOB_POOLS "filc_link=1")
endif()
unset(_filc_pools)
