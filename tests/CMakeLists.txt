# Вспомогательная функция: создаёт тестовый исполняемый файл
# и подключает к нему библиотеку ядра и GoogleTest.
function(add_attendance_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE attendance_core GTest::gtest)
    gtest_discover_tests(${name})
endfunction()

add_attendance_test(test_core test_core.cpp)
add_attendance_test(test_database test_database.cpp)

# test_export создаёт QTableWidget, поэтому ему нужен QApplication со своим main()
# и исходник Xlsx.cpp наравне с GUI.
add_executable(test_export
    test_export.cpp
    ${PROJECT_SOURCE_DIR}/src/gui/Xlsx.cpp
    ${PROJECT_SOURCE_DIR}/include/gui/Xlsx.h
)
target_link_libraries(test_export PRIVATE attendance_core Qt6::Widgets GTest::gtest)
gtest_discover_tests(test_export PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")