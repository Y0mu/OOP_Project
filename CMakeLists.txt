cmake_minimum_required(VERSION 3.21)

project(AttendanceSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

include(CTest)

find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    add_custom_target(docs
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating Doxygen documentation in docs/doxygen/html"
        VERBATIM
    )
endif()

# Core lib. No Qt here.
add_library(attendance_core STATIC
    src/core/TextUtils.cpp
    src/core/DateUtils.cpp
    src/core/Validators.cpp

    src/domain/Enums.cpp
    src/domain/Person.cpp
    src/domain/Student.cpp
    src/domain/Teacher.cpp
    src/domain/Subject.cpp
    src/domain/Lesson.cpp
    src/domain/AttendanceRecord.cpp

    src/factory/EducationalEntityFactory.cpp

    src/storage/CsvDataStorage.cpp

    src/database/DatabaseManager.cpp

    src/report/ReportUtils.cpp
    src/report/ReportStrategies.cpp
)

target_include_directories(attendance_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(attendance_core PUBLIC /W4 /utf-8)
else()
    target_compile_options(attendance_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

# Qt GUI + SQLite.
# Hint for CMake if Qt is in the default MSYS2 folder.
if(NOT DEFINED CMAKE_PREFIX_PATH AND EXISTS "C:/msys64/mingw64/lib/cmake/Qt6")
    set(CMAKE_PREFIX_PATH "C:/msys64/mingw64")
endif()

find_package(Qt6 QUIET COMPONENTS Widgets Sql)

if(Qt6_FOUND)
    # SQLite storage as a separate lib (only QtSql).
    add_library(attendance_sqlite STATIC
        src/storage/SqliteDataStorage.cpp
        include/storage/SqliteDataStorage.h
    )

    target_link_libraries(attendance_sqlite PUBLIC
        attendance_core
        Qt6::Sql
    )

    set_target_properties(attendance_sqlite PROPERTIES AUTOMOC ON)

    add_executable(attendance_gui WIN32
        src/gui/main_gui.cpp

        src/gui/MainWindow.cpp
        include/gui/MainWindow.h

        src/gui/AttendanceGridWidget.cpp
        include/gui/AttendanceGridWidget.h

        src/gui/AttendancePage.cpp
        include/gui/AttendancePage.h

        src/gui/SaveScheduler.cpp
        include/gui/SaveScheduler.h

        src/gui/AttendanceDialogs.cpp
        include/gui/AttendanceDialogs.h

        src/gui/StudentsPage.cpp
        include/gui/StudentsPage.h

        src/gui/TeachersPage.cpp
        include/gui/TeachersPage.h

        src/gui/SubjectsPage.cpp
        include/gui/SubjectsPage.h

        src/gui/LessonsPage.cpp
        include/gui/LessonsPage.h

        src/gui/ReportsPage.cpp
        include/gui/ReportsPage.h

        src/gui/XlsxExport.cpp
        include/gui/XlsxExport.h

        src/gui/StatementSheet.cpp
        include/gui/StatementSheet.h

        src/gui/ReportSheet.cpp
        include/gui/ReportSheet.h

        include/gui/Theme.h
        include/gui/Widgets.h
        include/gui/GuiHelpers.h
    )

    target_link_libraries(attendance_gui PRIVATE
        attendance_core
        attendance_sqlite
        Qt6::Widgets
        Qt6::Sql
    )

    set_target_properties(attendance_gui PROPERTIES
        AUTOMOC ON
        WIN32_EXECUTABLE TRUE
    )

    if(BUILD_TESTING)
        find_package(Qt6 QUIET COMPONENTS Test)
        if(Qt6Test_FOUND)
            add_subdirectory(tests)
        else()
            message(STATUS "Qt6 Test not found: tests are skipped")
        endif()
    endif()

    # Copy Qt DLLs next to the exe.
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS ${Qt6_DIR}/../../../bin)
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_target(deploy_gui
            COMMAND ${WINDEPLOYQT_EXECUTABLE}
                    --no-translations
                    --no-compiler-runtime
                    $<TARGET_FILE:attendance_gui>
            DEPENDS attendance_gui
            COMMENT "Copy Qt DLLs next to attendance_gui.exe"
        )
    endif()
else()
    message(STATUS "Qt6 not found: building console version only")
endif()
