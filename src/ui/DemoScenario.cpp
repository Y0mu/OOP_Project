#include "ui/DemoScenario.h"

#include "database/DatabaseManager.h"
#include "domain/Enums.h"
#include "domain/Lesson.h"
#include "domain/Person.h"
#include "domain/Student.h"
#include "domain/Teacher.h"
#include "report/ReportStrategies.h"
#include "storage/CsvDataStorage.h"

#include <iostream>
#include <memory>
#include <vector>

namespace attendance {

void DemoScenario::run(DatabaseManager& database,
                       const std::string& dataDirectory) {
    database.setStorage(std::make_unique<CsvDataStorage>(dataDirectory));
    database.clear();

    std::cout << "\n=== ДЕМОНСТРАЦИОННЫЙ СЦЕНАРИЙ ===\n\n";
    std::cout << "1. Добавление преподавателей и студентов...\n";

    const auto ivanov = database.addTeacher(
        "Иванов Иван Петрович",
        "Кафедра интеллектуальных систем теплофизики",
        "Доцент");
    const auto petrova = database.addTeacher(
        "Петрова Анна Сергеевна",
        "Кафедра интеллектуальных систем теплофизики",
        "Старший преподаватель");

    const std::vector<std::string> subjects = {
        "Ин. яз.",
        "Мет. алг. и анализа",
        "ТВ и МС",
        "Философия",
        "Физкультура и спорт",
        "Теория БД SQL",
        "Введ. в проект",
        "Операц. системы",
        "Основы ООП",
        "Комп. инж. графика"};
    for (const auto& subject : subjects) {
        database.addSubject(subject);
    }

    const auto smirnov = database.addStudent("Смирнов Алексей Игоревич", "БИ-21");
    const auto kuznetsova = database.addStudent("Кузнецова Мария Сергеевна", "БИ-21");
    const auto popov = database.addStudent("Попов Дмитрий Андреевич", "БИ-21");
    const auto sokolova = database.addStudent("Соколова Елена Викторовна", "БИ-22");
    const auto morozov = database.addStudent("Морозов Никита Павлович", "БИ-22");

    std::cout << "   Преподавателей: " << database.teacherCount()
              << ", предметов: " << database.subjectCount()
              << ", студентов: " << database.studentCount() << "\n\n";

    std::cout << "2. Полиморфный вывод через std::vector<std::shared_ptr<Person>>:\n";
    std::vector<std::shared_ptr<Person>> people;
    for (const auto& entry : database.getStudents()) {
        people.push_back(entry.second);
    }
    for (const auto& entry : database.getTeachers()) {
        people.push_back(entry.second);
    }
    for (const auto& person : people) {
        // printInfo() is chosen by the real object type.
        std::cout << "   " << *person
                  << " [роль: " << person->getRole() << "]\n";
    }
    std::cout << '\n';

    std::cout << "3. Добавление учебных занятий...\n";
    const auto lesson1 = database.addLesson(
        "2026-11-03",
        "Основы ООП",
        "Инкапсуляция и абстракция",
        LessonType::Lecture,
        "БИ-21",
        ivanov->getId());
    const auto lesson2 = database.addLesson(
        "2026-11-05",
        "Основы ООП",
        "Наследование и полиморфизм",
        LessonType::Seminar,
        "БИ-21",
        ivanov->getId());
    const auto lesson3 = database.addLesson(
        "2026-11-06",
        "Основы ООП",
        "Практика: умные указатели",
        LessonType::Laboratory,
        "БИ-21",
        petrova->getId());
    const auto lesson4 = database.addLesson(
        "2026-11-10",
        "Теория БД SQL",
        "Нормальные формы",
        LessonType::Lecture,
        "БИ-22",
        petrova->getId());
    const auto lesson5 = database.addLesson(
        "2026-11-12",
        "Теория БД SQL",
        "SQL-запросы",
        LessonType::Laboratory,
        "БИ-22",
        petrova->getId());

    for (const auto& entry : database.getLessons()) {
        std::cout << "   " << *entry.second << "\n";
    }
    std::cout << '\n';

    std::cout << "4. Отметка посещаемости...\n";
    database.markAttendance(smirnov->getId(), lesson1->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(kuznetsova->getId(), lesson1->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(popov->getId(), lesson1->getId(),
                            AttendanceStatus::AbsentExcused);

    database.markAttendance(smirnov->getId(), lesson2->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(kuznetsova->getId(), lesson2->getId(),
                            AttendanceStatus::AbsentUnexcused);
    database.markAttendance(popov->getId(), lesson2->getId(),
                            AttendanceStatus::Present);

    // Popov has no mark for lesson 3 (shows "not marked").
    database.markAttendance(smirnov->getId(), lesson3->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(kuznetsova->getId(), lesson3->getId(),
                            AttendanceStatus::Present);

    database.markAttendance(sokolova->getId(), lesson4->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(morozov->getId(), lesson4->getId(),
                            AttendanceStatus::AbsentExcused);
    database.markAttendance(sokolova->getId(), lesson5->getId(),
                            AttendanceStatus::Present);
    database.markAttendance(morozov->getId(), lesson5->getId(),
                            AttendanceStatus::Present);

    std::cout << "   Отметок в журнале: " << database.attendanceCount() << "\n\n";

    std::cout << "5. Отчёт по студенту Кузнецовой М.С.:\n\n";
    const StudentReportStrategy studentReport(
        kuznetsova->getId(), "2026-11-01", "2026-11-30");
    std::cout << database.buildReport(studentReport) << "\n";

    std::cout << "6. Отчёт по группе БИ-21 за ноябрь 2026:\n\n";
    const GroupReportStrategy groupReport("БИ-21", "2026-11-01", "2026-11-30");
    std::cout << database.buildReport(groupReport) << "\n";

    std::cout << "7. Отчёт по занятию ID=" << lesson2->getId() << ":\n\n";
    const LessonReportStrategy lessonReport(lesson2->getId());
    std::cout << database.buildReport(lessonReport) << "\n";

    std::cout << "8. Сохранение и повторная загрузка данных...\n";
    database.save();
    std::cout << "   Данные сохранены в каталог: " << dataDirectory << "\n";

    database.clear();
    std::cout << "   После clear(): студентов " << database.studentCount()
              << ", занятий " << database.lessonCount() << "\n";

    database.load();
    std::cout << "   После load(): студентов " << database.studentCount()
              << ", преподавателей " << database.teacherCount()
              << ", занятий " << database.lessonCount()
              << ", отметок " << database.attendanceCount() << "\n\n";

    std::cout << "Демонстрация завершена успешно.\n";
}

} // namespace attendance
