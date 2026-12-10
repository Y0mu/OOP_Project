#include "ui/ConsoleApplication.h"

#include "core/Exceptions.h"
#include "core/TextUtils.h"
#include "core/Validators.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Teacher.h"
#include "report/ReportStrategies.h"
#include "report/ReportUtils.h"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace attendance {
namespace {

LessonType lessonTypeFromChoice(const std::string& choice) {
    if (choice == "1") {
        return LessonType::Lecture;
    }
    if (choice == "2") {
        return LessonType::Seminar;
    }
    if (choice == "3") {
        return LessonType::Laboratory;
    }
    throw ValidationException(
        "Некорректный тип занятия. Введите 1, 2 или 3.");
}

int parseId(const std::string& value, const std::string& fieldName) {
    try {
        std::size_t position = 0;
        const int parsed = std::stoi(value, &position);
        if (position != value.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return validators::requirePositiveId(parsed, fieldName);
    } catch (const ValidationException&) {
        throw;
    } catch (const std::exception&) {
        throw ValidationException("Поле «" + fieldName +
                                 "» должно быть целым положительным числом.");
    }
}

} // namespace

ConsoleApplication::ConsoleApplication(DatabaseManager& database,
                                       std::string dataDirectory)
    : database_(database), dataDirectory_(std::move(dataDirectory)) {}

void ConsoleApplication::run() {
    printBanner();

    if (database_.hasStorage()) {
        try {
            if (database_.getStorage().exists()) {
                database_.load();
                std::cout << "Данные загружены из каталога «" << dataDirectory_
                          << "».\n";
            } else {
                std::cout << "Сохранённых данных не найдено. Создан пустой набор.\n";
            }
        } catch (const AppException& error) {
            std::cout << "Не удалось загрузить данные: " << error.what() << "\n";
            std::cout << "Продолжаем с пустым набором. Обратите внимание: "
                         "сохранение перезапишет файлы.\n";
            database_.clear();
        }
    }

    bool running = true;
    while (running) {
        printMainMenu();
        try {
            switch (readInt("Ваш выбор: ")) {
            case 1:
                studentsMenu();
                break;
            case 2:
                teachersMenu();
                break;
            case 3:
                lessonsMenu();
                break;
            case 4:
                attendanceMenu();
                break;
            case 5:
                reportsMenu();
                break;
            case 6:
                saveData();
                break;
            case 7:
                loadData();
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        } catch (const AppException& error) {
            std::cout << "\nОшибка: " << error.what() << "\n";
            if (std::cin.eof()) {
                break;
            }
            pause();
        }
    }

    if (dirty_) {
        try {
            if (confirm("Сохранить изменения перед выходом? (1 - да, 0 - нет): ")) {
                database_.save();
                std::cout << "Данные сохранены в каталог «" << dataDirectory_
                          << "».\n";
            }
        } catch (const AppException& error) {
            std::cout << "Не удалось сохранить данные: " << error.what()
                      << "\n";
        }
    }

    std::cout << "Работа завершена.\n";
}

void ConsoleApplication::printBanner() const {
    std::cout << "============================================================\n";
    std::cout << "   СИСТЕМА УЧЁТА ПОСЕЩАЕМОСТИ УЧЕБНЫХ ЗАНЯТИЙ\n";
    std::cout << "   Курсовая работа по дисциплине «ООП»\n";
    std::cout << "============================================================\n";
}

void ConsoleApplication::printMainMenu() const {
    std::cout << "\n--- ГЛАВНОЕ МЕНЮ ---\n";
    std::cout << "1. Студенты (" << database_.studentCount() << ")\n";
    std::cout << "2. Преподаватели (" << database_.teacherCount() << ")\n";
    std::cout << "3. Занятия (" << database_.lessonCount() << ")\n";
    std::cout << "4. Посещаемость (" << database_.attendanceCount() << ")\n";
    std::cout << "5. Отчёты\n";
    std::cout << "6. Сохранить данные\n";
    std::cout << "7. Загрузить данные\n";
    std::cout << "0. Выход\n";
}

// Students

void ConsoleApplication::studentsMenu() {
    bool exitMenu = false;
    while (!exitMenu) {
        std::cout << "\n--- СТУДЕНТЫ ---\n";
        std::cout << "1. Показать список\n";
        std::cout << "2. Добавить студента\n";
        std::cout << "3. Редактировать студента\n";
        std::cout << "4. Удалить студента\n";
        std::cout << "0. Назад\n";

        try {
            switch (readInt("Выберите действие: ")) {
            case 1:
                showStudents();
                pause();
                break;
            case 2: {
                const std::string fullName = readLine("ФИО: ");
                const std::string group = readLine("Номер группы: ");
                const auto student = database_.addStudent(fullName, group);
                dirty_ = true;
                std::cout << "Добавлен: " << *student << "\n";
                break;
            }
            case 3: {
                const int id = readInt("ID студента: ");
                const auto student = database_.findStudent(id);
                std::cout << "Текущие данные: " << *student << "\n";
                const std::string fullName =
                    readLine("Новое ФИО (Enter - оставить): ");
                const std::string group =
                    readLine("Новая группа (Enter - оставить): ");
                database_.updateStudent(
                    id,
                    fullName.empty() ? student->getFullName() : fullName,
                    group.empty() ? student->getGroupNumber() : group);
                dirty_ = true;
                std::cout << "Данные студента обновлены.\n";
                break;
            }
            case 4: {
                const int id = readInt("ID студента: ");
                const auto student = database_.findStudent(id);
                if (confirm("Удалить студента «" + student->getFullName() +
                            "»? Его отметки также будут удалены. (1 - да, 0 - нет): ")) {
                    database_.removeStudent(id);
                    dirty_ = true;
                    std::cout << "Студент удалён.\n";
                } else {
                    std::cout << "Удаление отменено.\n";
                }
                break;
            }
            case 0:
                exitMenu = true;
                break;
            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        } catch (const AppException& error) {
            std::cout << "\nОшибка: " << error.what() << "\n";
            if (std::cin.eof()) {
                return;
            }
            pause();
        }
    }
}

void ConsoleApplication::showStudents() const {
    if (database_.getStudents().empty()) {
        std::cout << "Список студентов пуст.\n";
        return;
    }

    std::cout << text::padLeft("ID", 5) << "  "
              << text::padRight("ФИО", 36) << "  Группа\n";
    std::cout << std::string(60, '-') << "\n";
    for (const auto& entry : database_.getStudents()) {
        const auto& student = entry.second;
        std::cout << text::padLeft(std::to_string(student->getId()), 5) << "  "
                  << text::padRight(student->getFullName(), 36) << "  "
                  << student->getGroupNumber() << "\n";
    }
}

// Teachers

void ConsoleApplication::teachersMenu() {
    bool exitMenu = false;
    while (!exitMenu) {
        std::cout << "\n--- ПРЕПОДАВАТЕЛИ ---\n";
        std::cout << "1. Показать список\n";
        std::cout << "2. Добавить преподавателя\n";
        std::cout << "3. Редактировать преподавателя\n";
        std::cout << "4. Удалить преподавателя\n";
        std::cout << "0. Назад\n";

        try {
            switch (readInt("Выберите действие: ")) {
            case 1:
                showTeachers();
                pause();
                break;
            case 2: {
                const std::string fullName = readLine("ФИО: ");
                const std::string department = readLine("Кафедра: ");
                const std::string position = readLine("Должность: ");
                const auto teacher =
                    database_.addTeacher(fullName, department, position);
                dirty_ = true;
                std::cout << "Добавлен: " << *teacher << "\n";
                break;
            }
            case 3: {
                const int id = readInt("ID преподавателя: ");
                const auto teacher = database_.findTeacher(id);
                std::cout << "Текущие данные: " << *teacher << "\n";
                const std::string fullName =
                    readLine("Новое ФИО (Enter - оставить): ");
                const std::string department =
                    readLine("Новая кафедра (Enter - оставить): ");
                const std::string position =
                    readLine("Новая должность (Enter - оставить): ");
                database_.updateTeacher(
                    id,
                    fullName.empty() ? teacher->getFullName() : fullName,
                    department.empty() ? teacher->getDepartment() : department,
                    position.empty() ? teacher->getPosition() : position);
                dirty_ = true;
                std::cout << "Данные преподавателя обновлены.\n";
                break;
            }
            case 4: {
                const int id = readInt("ID преподавателя: ");
                const auto teacher = database_.findTeacher(id);
                if (confirm("Удалить преподавателя «" + teacher->getFullName() +
                            "»? (1 - да, 0 - нет): ")) {
                    database_.removeTeacher(id);
                    dirty_ = true;
                    std::cout << "Преподаватель удалён.\n";
                } else {
                    std::cout << "Удаление отменено.\n";
                }
                break;
            }
            case 0:
                exitMenu = true;
                break;
            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        } catch (const AppException& error) {
            std::cout << "\nОшибка: " << error.what() << "\n";
            if (std::cin.eof()) {
                return;
            }
            pause();
        }
    }
}

void ConsoleApplication::showTeachers() const {
    if (database_.getTeachers().empty()) {
        std::cout << "Список преподавателей пуст.\n";
        return;
    }

    std::cout << text::padLeft("ID", 5) << "  "
              << text::padRight("ФИО", 36) << "  "
              << text::padRight("Кафедра", 40) << "  "
              << "Должность\n";
    std::cout << std::string(112, '-') << "\n";
    for (const auto& entry : database_.getTeachers()) {
        const auto& teacher = entry.second;
        std::cout << text::padLeft(std::to_string(teacher->getId()), 5) << "  "
                  << text::padRight(teacher->getFullName(), 36) << "  "
                  << text::padRight(teacher->getDepartment(), 40) << "  "
                  << teacher->getPosition() << "\n";
    }
}

// Lessons

void ConsoleApplication::lessonsMenu() {
    bool exitMenu = false;
    while (!exitMenu) {
        std::cout << "\n--- ЗАНЯТИЯ ---\n";
        std::cout << "1. Показать список\n";
        std::cout << "2. Добавить занятие\n";
        std::cout << "3. Редактировать занятие\n";
        std::cout << "4. Удалить занятие\n";
        std::cout << "0. Назад\n";

        try {
            switch (readInt("Выберите действие: ")) {
            case 1:
                showLessons();
                pause();
                break;
            case 2: {
                if (database_.getTeachers().empty()) {
                    std::cout << "Сначала добавьте хотя бы одного преподавателя.\n";
                    break;
                }
                showTeachers();
                const int teacherId = readInt("ID преподавателя: ");
                database_.findTeacher(teacherId);
                const std::string date =
                    readRequiredDate("Дата (YYYY-MM-DD): ");
                const std::string discipline = readLine("Предмет: ");
                const std::string topic = readLine("Тема занятия: ");
                const LessonType type = readLessonType();
                const std::string group = readLine("Номер группы: ");
                const auto lesson = database_.addLesson(
                    date, discipline, topic, type, group, teacherId);
                dirty_ = true;
                std::cout << "Добавлено: " << *lesson << "\n";
                break;
            }
            case 3: {
                const int id = readInt("ID занятия: ");
                const auto lesson = database_.findLesson(id);
                std::cout << "Текущие данные: " << *lesson << "\n";

                const std::string date =
                    readLine("Новая дата (Enter - оставить): ");
                const std::string discipline =
                    readLine("Новый предмет (Enter - оставить): ");
                const std::string topic =
                    readLine("Новая тема (Enter - оставить): ");
                const std::string group =
                    readLine("Новая группа (Enter - оставить): ");
                const std::string typeChoice =
                    readLine("Новый тип (1/2/3, Enter - оставить): ");
                const std::string teacherChoice =
                    readLine("Новый ID преподавателя (Enter - оставить): ");

                LessonType type = lesson->getType();
                if (!typeChoice.empty()) {
                    type = lessonTypeFromChoice(typeChoice);
                }

                int teacherId = lesson->getTeacherId();
                if (!teacherChoice.empty()) {
                    teacherId = parseId(teacherChoice, "ID преподавателя");
                    database_.findTeacher(teacherId);
                }

                database_.updateLesson(
                    id,
                    date.empty() ? lesson->getDate() : date,
                    discipline.empty() ? lesson->getDiscipline() : discipline,
                    topic.empty() ? lesson->getTopic() : topic,
                    type,
                    group.empty() ? lesson->getGroupNumber() : group,
                    teacherId);
                dirty_ = true;
                std::cout << "Данные занятия обновлены.\n";
                break;
            }
            case 4: {
                const int id = readInt("ID занятия: ");
                const auto lesson = database_.findLesson(id);
                if (confirm("Удалить занятие ID=" + std::to_string(id) +
                            "? Его отметки также будут удалены. (1 - да, 0 - нет): ")) {
                    database_.removeLesson(id);
                    dirty_ = true;
                    std::cout << "Занятие удалено.\n";
                } else {
                    std::cout << "Удаление отменено.\n";
                }
                break;
            }
            case 0:
                exitMenu = true;
                break;
            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        } catch (const AppException& error) {
            std::cout << "\nОшибка: " << error.what() << "\n";
            if (std::cin.eof()) {
                return;
            }
            pause();
        }
    }
}

void ConsoleApplication::showLessons() const {
    if (database_.getLessons().empty()) {
        std::cout << "Список занятий пуст.\n";
        return;
    }

    std::cout << text::padLeft("ID", 4) << "  "
              << text::padRight("Дата", 12) << "  "
              << text::padRight("Предмет", 30) << "  "
              << text::padRight("Тема", 32) << "  "
              << text::padRight("Тип", 16) << "  "
              << text::padRight("Группа", 10) << "  "
              << "Преподаватель\n";
    std::cout << std::string(160, '-') << "\n";

    for (const auto& entry : database_.getLessons()) {
        const auto& lesson = entry.second;
        const auto teacher = database_.findTeacher(lesson->getTeacherId());
        std::cout << text::padLeft(std::to_string(lesson->getId()), 4) << "  "
                  << text::padRight(lesson->getDate(), 12) << "  "
                  << text::padRight(lesson->getDiscipline(), 30) << "  "
                  << text::padRight(lesson->getTopic(), 32) << "  "
                  << text::padRight(toRussian(lesson->getType()), 16) << "  "
                  << text::padRight(lesson->getGroupNumber(), 10) << "  "
                  << teacher->getFullName() << "\n";
    }
}

void ConsoleApplication::showLessonAttendance(int lessonId) const {
    const auto lesson = database_.findLesson(lessonId);
    const auto students =
        studentsOfGroup(database_, lesson->getGroupNumber());

    std::cout << "Текущие отметки занятия ID=" << lessonId
              << " (группа " << lesson->getGroupNumber() << "):\n";
    if (students.empty()) {
        std::cout << "  В группе нет студентов.\n";
        return;
    }

    std::cout << "  " << text::padLeft("ID", 4) << "  "
              << text::padRight("ФИО", 36) << "  " << "Статус\n";
    for (const auto& student : students) {
        const std::string status =
            database_.hasAttendance(student->getId(), lessonId)
                ? toRussian(database_.getAttendanceStatus(student->getId(),
                                                          lessonId))
                : "Не отмечен";
        std::cout << "  " << text::padLeft(std::to_string(student->getId()), 4)
                  << "  " << text::padRight(student->getFullName(), 36) << "  "
                  << status << "\n";
    }
}

// Attendance

void ConsoleApplication::attendanceMenu() {
    bool exitMenu = false;
    while (!exitMenu) {
        std::cout << "\n--- ПОСЕЩАЕМОСТЬ ---\n";
        std::cout << "1. Отметить посещаемость занятия\n";
        std::cout << "2. Показать отметки занятия\n";
        std::cout << "3. Удалить отметку\n";
        std::cout << "0. Назад\n";

        try {
            switch (readInt("Выберите действие: ")) {
            case 1: {
                if (database_.getLessons().empty()) {
                    std::cout << "Сначала добавьте хотя бы одно занятие.\n";
                    break;
                }
                showLessons();
                const int lessonId = readInt("ID занятия: ");
                const auto lesson = database_.findLesson(lessonId);
                showLessonAttendance(lessonId);

                std::cout << "\n1. Отметить всех присутствующими\n";
                std::cout << "2. Отметить выборочно\n";
                std::cout << "0. Отмена\n";
                const int mode = readInt("Режим: ");
                if (mode == 1) {
                    const auto students =
                        studentsOfGroup(database_, lesson->getGroupNumber());
                    if (students.empty()) {
                        std::cout << "В группе «" << lesson->getGroupNumber()
                                  << "» нет студентов.\n";
                        break;
                    }
                    for (const auto& student : students) {
                        database_.markAttendance(student->getId(),
                                                 lessonId,
                                                 AttendanceStatus::Present);
                    }
                    dirty_ = true;
                    std::cout << "Отмечено присутствующими: "
                              << students.size() << " студент(ов).\n";
                } else if (mode == 2) {
                    std::cout << "Введите ID студента и статус. "
                                 "ID=0 завершает ввод.\n";
                    while (true) {
                        const int studentId =
                            readInt("ID студента (0 - завершить): ");
                        if (studentId == 0) {
                            break;
                        }

                        const auto student = database_.findStudent(studentId);
                        if (student->getGroupNumber() !=
                            lesson->getGroupNumber()) {
                            std::cout << "Студент учится в группе «"
                                      << student->getGroupNumber()
                                      << "», а занятие — для группы «"
                                      << lesson->getGroupNumber() << "».\n";
                            continue;
                        }

                        const AttendanceStatus status = readAttendanceStatus();
                        database_.markAttendance(studentId, lessonId, status);
                        dirty_ = true;
                        std::cout << "Отмечено: " << student->getFullName()
                                  << " — " << toRussian(status) << "\n";
                    }
                } else if (mode != 0) {
                    std::cout << "Неизвестный режим.\n";
                }
                break;
            }
            case 2: {
                if (database_.getLessons().empty()) {
                    std::cout << "Список занятий пуст.\n";
                    break;
                }
                showLessons();
                const int lessonId = readInt("ID занятия: ");
                showLessonAttendance(lessonId);
                pause();
                break;
            }
            case 3: {
                const int lessonId = readInt("ID занятия: ");
                const int studentId = readInt("ID студента: ");
                database_.removeAttendance(studentId, lessonId);
                dirty_ = true;
                std::cout << "Отметка удалена.\n";
                break;
            }
            case 0:
                exitMenu = true;
                break;
            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        } catch (const AppException& error) {
            std::cout << "\nОшибка: " << error.what() << "\n";
            if (std::cin.eof()) {
                return;
            }
            pause();
        }
    }
}

// Reports

void ConsoleApplication::reportsMenu() {
    bool exitMenu = false;
    while (!exitMenu) {
        std::cout << "\n--- ОТЧЁТЫ ---\n";
        std::cout << "1. Сводка по студенту\n";
        std::cout << "2. Сводка по группе за период\n";
        std::cout << "3. Сводка по занятию\n";
        std::cout << "0. Назад\n";

        try {
            switch (readInt("Выберите действие: ")) {
            case 1: {
                showStudents();
                const int studentId = readInt("ID студента: ");
                const std::string from = readOptionalDate(
                    "Начало периода (YYYY-MM-DD, Enter - без ограничения): ");
                const std::string to = readOptionalDate(
                    "Конец периода (YYYY-MM-DD, Enter - без ограничения): ");
                const StudentReportStrategy strategy(studentId, from, to);
                std::cout << "\n" << database_.buildReport(strategy);
                pause();
                break;
            }
            case 2: {
                const std::string group = readLine("Номер группы: ");
                const std::string from = readOptionalDate(
                    "Начало периода (YYYY-MM-DD, Enter - без ограничения): ");
                const std::string to = readOptionalDate(
                    "Конец периода (YYYY-MM-DD, Enter - без ограничения): ");
                const GroupReportStrategy strategy(group, from, to);
                std::cout << "\n" << database_.buildReport(strategy);
                pause();
                break;
            }
            case 3: {
                if (database_.getLessons().empty()) {
                    std::cout << "Список занятий пуст.\n";
                    break;
                }
                showLessons();
                const int lessonId = readInt("ID занятия: ");
                const LessonReportStrategy strategy(lessonId);
                std::cout << "\n" << database_.buildReport(strategy);
                pause();
                break;
            }
            case 0:
                exitMenu = true;
                break;
            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        } catch (const AppException& error) {
            std::cout << "\nОшибка: " << error.what() << "\n";
            if (std::cin.eof()) {
                return;
            }
            pause();
        }
    }
}

// Input / output

std::string ConsoleApplication::readLine(const std::string& prompt) const {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw AppException("Поток ввода завершён.");
    }
    return text::trim(line);
}

int ConsoleApplication::readInt(const std::string& prompt) const {
    while (true) {
        const std::string value = readLine(prompt);
        try {
            std::size_t position = 0;
            const int parsed = std::stoi(value, &position);
            if (position == value.size()) {
                return parsed;
            }
        } catch (const std::exception&) {
            // A clear message is printed below.
        }
        std::cout << "Ошибка: введите целое число.\n";
    }
}

std::string ConsoleApplication::readRequiredDate(
    const std::string& prompt) const {
    while (true) {
        const std::string value = readLine(prompt);
        try {
            return validators::requireIsoDate(value);
        } catch (const ValidationException& error) {
            std::cout << error.what() << "\n";
        }
    }
}

std::string ConsoleApplication::readOptionalDate(
    const std::string& prompt) const {
    while (true) {
        const std::string value = readLine(prompt);
        if (value.empty()) {
            return "";
        }
        try {
            return validators::requireIsoDate(value);
        } catch (const ValidationException& error) {
            std::cout << error.what() << "\n";
        }
    }
}

LessonType ConsoleApplication::readLessonType() const {
    std::cout << "Тип занятия: 1 - лекция, 2 - семинар, 3 - лабораторная\n";
    while (true) {
        const int choice = readInt("Тип: ");
        switch (choice) {
        case 1:
            return LessonType::Lecture;
        case 2:
            return LessonType::Seminar;
        case 3:
            return LessonType::Laboratory;
        default:
            std::cout << "Введите 1, 2 или 3.\n";
            break;
        }
    }
}

AttendanceStatus ConsoleApplication::readAttendanceStatus() const {
    std::cout << "Статус: 1 - присутствовал, "
                 "2 - отсутствовал по уважительной причине, "
                 "3 - отсутствовал по неуважительной причине\n";
    while (true) {
        const int choice = readInt("Статус: ");
        switch (choice) {
        case 1:
            return AttendanceStatus::Present;
        case 2:
            return AttendanceStatus::AbsentExcused;
        case 3:
            return AttendanceStatus::AbsentUnexcused;
        default:
            std::cout << "Введите 1, 2 или 3.\n";
            break;
        }
    }
}

bool ConsoleApplication::confirm(const std::string& prompt) const {
    const std::string answer = readLine(prompt);
    return answer == "1" || answer == "y" || answer == "Y" ||
           answer == "yes" || answer == "д" || answer == "да";
}

void ConsoleApplication::pause() const {
    std::cout << "\nНажмите Enter для продолжения...";
    std::string ignored;
    std::getline(std::cin, ignored);
}

void ConsoleApplication::saveData() {
    try {
        database_.save();
        dirty_ = false;
        std::cout << "Данные сохранены в каталог «" << dataDirectory_ << "».\n";
    } catch (const AppException& error) {
        std::cout << "Ошибка сохранения: " << error.what() << "\n";
    }
}

void ConsoleApplication::loadData() {
    if (dirty_ &&
        !confirm("Текущие несохранённые изменения будут потеряны. "
                 "Продолжить? (1 - да, 0 - нет): ")) {
        return;
    }

    try {
        database_.load();
        dirty_ = false;
        std::cout << "Данные загружены из каталога «" << dataDirectory_
                  << "».\n";
    } catch (const AppException& error) {
        std::cout << "Ошибка загрузки: " << error.what() << "\n";
    }
}

} // namespace attendance
