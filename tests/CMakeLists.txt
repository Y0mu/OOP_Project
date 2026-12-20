add_executable(test_core test_core.cpp)
target_link_libraries(test_core PRIVATE attendance_core)
add_test(NAME test_core COMMAND test_core)

add_executable(test_database test_database.cpp)
target_link_libraries(test_database PRIVATE attendance_core)
add_test(NAME test_database COMMAND test_database)

add_executable(test_export
    test_export.cpp
    ${PROJECT_SOURCE_DIR}/src/gui/Xlsx.cpp
    ${PROJECT_SOURCE_DIR}/include/gui/Xlsx.h
)
target_link_libraries(test_export PRIVATE attendance_core Qt6::Widgets)
add_test(NAME test_export COMMAND test_export)
