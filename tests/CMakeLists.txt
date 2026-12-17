function(add_attendance_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE attendance_core Qt6::Test)
    set_target_properties(${name} PROPERTIES AUTOMOC ON)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_attendance_test(test_core test_core.cpp)
add_attendance_test(test_database test_database.cpp)
add_attendance_test(test_reports test_reports.cpp)
add_attendance_test(test_csv test_csv.cpp)

add_executable(test_gui_helpers test_gui_helpers.cpp)
target_link_libraries(test_gui_helpers PRIVATE attendance_core Qt6::Widgets Qt6::Test)
set_target_properties(test_gui_helpers PROPERTIES AUTOMOC ON)
add_test(NAME test_gui_helpers COMMAND test_gui_helpers)
set_tests_properties(test_gui_helpers PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_sqlite test_sqlite.cpp)
target_link_libraries(test_sqlite PRIVATE attendance_sqlite Qt6::Sql Qt6::Test)
set_target_properties(test_sqlite PROPERTIES AUTOMOC ON)
add_test(NAME test_sqlite COMMAND test_sqlite)

add_executable(test_scheduler
    test_scheduler.cpp
    ${PROJECT_SOURCE_DIR}/src/gui/SaveScheduler.cpp
    ${PROJECT_SOURCE_DIR}/include/gui/SaveScheduler.h
)
target_link_libraries(test_scheduler PRIVATE attendance_core Qt6::Test)
set_target_properties(test_scheduler PROPERTIES AUTOMOC ON)
add_test(NAME test_scheduler COMMAND test_scheduler)

add_executable(test_export
    test_export.cpp
    ${PROJECT_SOURCE_DIR}/src/gui/XlsxExport.cpp
    ${PROJECT_SOURCE_DIR}/include/gui/XlsxExport.h
    ${PROJECT_SOURCE_DIR}/src/gui/StatementSheet.cpp
    ${PROJECT_SOURCE_DIR}/include/gui/StatementSheet.h
    ${PROJECT_SOURCE_DIR}/src/gui/ReportSheet.cpp
    ${PROJECT_SOURCE_DIR}/include/gui/ReportSheet.h
)
target_include_directories(test_export PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(test_export PRIVATE Qt6::Widgets Qt6::Test)
set_target_properties(test_export PROPERTIES AUTOMOC ON)
add_test(NAME test_export COMMAND test_export)
set_tests_properties(test_export PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
