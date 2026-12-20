cmake_minimum_required(VERSION 3.21 FATAL_ERROR)

project(AttendanceSystem VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
enable_testing()

# Ищем Doxygen через find_program, а не find_package(Doxygen):
# на Windows Doxygen не работает, если в пути проекта есть русские буквы.
find_program(DOXYGEN_EXECUTABLE NAMES doxygen
    HINTS "D:/msys64/mingw64/bin" "C:/msys64/mingw64/bin"
)
if(DOXYGEN_EXECUTABLE)
    add_custom_target(docs
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_SOURCE_DIR}/docs/doxygen
        COMMAND ${DOXYGEN_EXECUTABLE} Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating Doxygen documentation in docs/doxygen/html"
        VERBATIM
    )
endif()

# Подсказка CMake, если Qt установлен в стандартную папку MSYS2.
if(NOT DEFINED CMAKE_PREFIX_PATH AND EXISTS "C:/msys64/mingw64/lib/cmake/Qt6")
    set(CMAKE_PREFIX_PATH "C:/msys64/mingw64")
endif()

find_package(Qt6 QUIET COMPONENTS Core Sql Widgets)
if(NOT Qt6_FOUND)
    message(STATUS "Qt6 not found: nothing to build")
    return()
endif()

add_library(attendance_core STATIC
    src/domain/Domain.cpp
    src/database/Database.cpp
    src/report/GroupReport.cpp
)

target_include_directories(attendance_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(attendance_core PUBLIC
    Qt6::Core
    Qt6::Sql
)

if(MSVC)
    target_compile_options(attendance_core PUBLIC /W4 /utf-8)
else()
    target_compile_options(attendance_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(attendance_gui WIN32
    src/gui/main.cpp
    src/gui/MainWindow.cpp
    include/gui/MainWindow.h
    src/gui/AttendancePage.cpp
    include/gui/AttendancePage.h
    src/gui/CrudPage.cpp
    include/gui/CrudPage.h
    src/gui/ReportPage.cpp
    include/gui/ReportPage.h
    src/gui/Forms.cpp
    include/gui/Forms.h
    src/gui/Xlsx.cpp
    include/gui/Xlsx.h
    include/gui/Theme.h
    include/gui/ComboSearch.h
)

target_link_libraries(attendance_gui PRIVATE
    attendance_core
    Qt6::Widgets
)

if(BUILD_TESTING)
    # GoogleTest: используем установленный пакет, иначе скачиваем через FetchContent.
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    include(GoogleTest)
    add_subdirectory(tests)
endif()

# Копируем DLL Qt рядом с exe, чтобы программа запускалась без MSYS2.
find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS ${Qt6_DIR}/../../../bin)
# windeployqt не копирует runtime MinGW, поэтому копируем его сами.
set(MINGW_RUNTIME_COMMANDS)
if(MINGW)
    get_filename_component(MINGW_RUNTIME_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(RUNTIME_DLL libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll)
        list(APPEND MINGW_RUNTIME_COMMANDS
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${MINGW_RUNTIME_DIR}/${RUNTIME_DLL}"
                    "$<TARGET_FILE_DIR:attendance_gui>"
        )
    endforeach()
endif()
if(WINDEPLOYQT_EXECUTABLE)
    add_custom_target(deploy_gui
        COMMAND ${WINDEPLOYQT_EXECUTABLE}
                --no-translations
                $<TARGET_FILE:attendance_gui>
        ${MINGW_RUNTIME_COMMANDS}
        DEPENDS attendance_gui
        COMMENT "Copy Qt DLLs next to attendance_gui.exe"
    )
endif()
