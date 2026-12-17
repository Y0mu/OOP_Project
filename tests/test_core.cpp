#include <QtTest/QtTest>

#include "core/DateUtils.h"
#include "core/Exceptions.h"
#include "core/TextUtils.h"
#include "core/Validators.h"
#include "domain/AttendanceRecord.h"
#include "domain/Enums.h"
#include "domain/Lesson.h"
#include "domain/Person.h"
#include "domain/Student.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "factory/EducationalEntityFactory.h"

#include <memory>
#include <sstream>

using namespace attendance;

namespace {

QString qs(const std::string& value) {
    return QString::fromStdString(value);
}

} // namespace

class TestCore : public QObject {
    Q_OBJECT

private slots:
    void polymorphicPeople();
    void studentValidation();
    void teacherValidation();
    void lessonValidation();
    void attendanceRecordValidation();
    void enumConversions();
    void dateChecks();
    void validatorsCheckInput();
    void textHelpers();
    void factoryCreatesEntities();
};

void TestCore::polymorphicPeople() {
    Student student(7, "  Иванов Иван Иванович  ", " 25943 ");
    QCOMPARE(qs(student.getFullName()), QStringLiteral("Иванов Иван Иванович"));
    QCOMPARE(qs(student.getGroupNumber()), QStringLiteral("25943"));

    Teacher teacher(3, "Петров Пётр Петрович", "Кафедра систем", "доцент");

    Person* first = &student;
    Person* second = &teacher;

    // The same base class calls different methods.
    QCOMPARE(qs(first->getRole()), QStringLiteral("student"));
    QCOMPARE(qs(first->getRoleRu()), QStringLiteral("Студент"));
    QCOMPARE(qs(second->getRole()), QStringLiteral("teacher"));
    QCOMPARE(qs(second->getRoleRu()), QStringLiteral("Преподаватель"));

    QVERIFY(qs(first->info()).contains(QStringLiteral("группа: 25943")));
    QVERIFY(qs(second->info()).contains(QStringLiteral("кафедра: Кафедра систем")));
    QVERIFY(qs(second->info()).contains(QStringLiteral("должность: доцент")));

    std::ostringstream out;
    out << *first << '\n' << *second;
    QVERIFY(qs(out.str()).contains(QStringLiteral("[Студент]")));
    QVERIFY(qs(out.str()).contains(QStringLiteral("[Преподаватель]")));

    Subject subject(5, "  Операционные системы  ");
    QCOMPARE(subject.getId(), 5);
    QCOMPARE(qs(subject.getName()), QStringLiteral("Операционные системы"));
    std::ostringstream subjectOut;
    subject.printInfo(subjectOut);
    QVERIFY(qs(subjectOut.str()).contains(QStringLiteral("Операционные системы")));
}

void TestCore::studentValidation() {
    Student student(1, "Иванов Иван Иванович", "25943");

    student.setFullName("  Сидоров Сидор Сидорович  ");
    student.setGroupNumber(" 25942/1 ");
    QCOMPARE(qs(student.getFullName()), QStringLiteral("Сидоров Сидор Сидорович"));
    QCOMPARE(qs(student.getGroupNumber()), QStringLiteral("25942/1"));

    QVERIFY_EXCEPTION_THROWN(Student(0, "Иванов Иван", "25943"), ValidationException);
    QVERIFY_EXCEPTION_THROWN(Student(1, "Ив", "25943"), ValidationException);
    QVERIFY_EXCEPTION_THROWN(Student(1, "Иван 2", "25943"), ValidationException);
    QVERIFY_EXCEPTION_THROWN(Student(1, "Иванов Иван", "2"), ValidationException);
    QVERIFY_EXCEPTION_THROWN(Student(1, "Иванов Иван", "259 43"), ValidationException);

    // A bad value must not replace the old one.
    QVERIFY_EXCEPTION_THROWN(student.setFullName("   "), ValidationException);
    QVERIFY_EXCEPTION_THROWN(student.setGroupNumber("?"), ValidationException);
    QCOMPARE(qs(student.getFullName()), QStringLiteral("Сидоров Сидор Сидорович"));
    QCOMPARE(qs(student.getGroupNumber()), QStringLiteral("25942/1"));
}

void TestCore::teacherValidation() {
    Teacher teacher(2, "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    QCOMPARE(qs(teacher.getDepartment()), QStringLiteral("Кафедра систем"));
    QCOMPARE(qs(teacher.getPosition()), QStringLiteral("профессор"));

    QVERIFY_EXCEPTION_THROWN(
        Teacher(2, "Иртегов Дмитрий Валентинович", "К", "профессор"),
        ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        Teacher(2, "Иртегов Дмитрий Валентинович", "Кафедра систем", "п"),
        ValidationException);

    QVERIFY_EXCEPTION_THROWN(teacher.setDepartment(" "), ValidationException);
    QVERIFY_EXCEPTION_THROWN(teacher.setPosition(""), ValidationException);
    QCOMPARE(qs(teacher.getDepartment()), QStringLiteral("Кафедра систем"));
    QCOMPARE(qs(teacher.getPosition()), QStringLiteral("профессор"));
}

void TestCore::lessonValidation() {
    Lesson lesson(4,
                  " 2026-12-08 ",
                  " Теория баз данных SQL ",
                  "  ",
                  LessonType::Laboratory,
                  " 25943 ",
                  1);
    QCOMPARE(lesson.getId(), 4);
    QCOMPARE(qs(lesson.getDate()), QStringLiteral("2026-12-08"));
    QCOMPARE(qs(lesson.getDiscipline()), QStringLiteral("Теория баз данных SQL"));
    QVERIFY(lesson.getTopic().empty());
    QVERIFY(lesson.getType() == LessonType::Laboratory);
    QCOMPARE(qs(lesson.getGroupNumber()), QStringLiteral("25943"));
    QCOMPARE(lesson.getTeacherId(), 1);

    lesson.setTopic("  Семинар \"SQL\"  ");
    lesson.setType(LessonType::Seminar);
    QCOMPARE(qs(lesson.getTopic()), QStringLiteral("Семинар \"SQL\""));
    QVERIFY(lesson.getType() == LessonType::Seminar);

    QVERIFY_EXCEPTION_THROWN(
        Lesson(1, "2026-02-30", "ОС", "Тема", LessonType::Lecture, "25943", 1),
        ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        Lesson(1, "2026-12-08", "О", "Тема", LessonType::Lecture, "25943", 1),
        ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        Lesson(1, "2026-12-08", "ОС", "Тема", LessonType::Lecture, "25943", 0),
        ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        Lesson(1, "2026-12-08", "ОС", "Тема",
               static_cast<LessonType>(99), "25943", 1),
        ValidationException);

    QVERIFY_EXCEPTION_THROWN(lesson.setDate("2026-13-01"), ValidationException);
    QVERIFY_EXCEPTION_THROWN(lesson.setDiscipline(""), ValidationException);
    QVERIFY_EXCEPTION_THROWN(lesson.setGroupNumber(""), ValidationException);
    QVERIFY_EXCEPTION_THROWN(lesson.setTeacherId(-1), ValidationException);
    QVERIFY_EXCEPTION_THROWN(lesson.setType(static_cast<LessonType>(-5)),
                             ValidationException);
    QCOMPARE(qs(lesson.getDate()), QStringLiteral("2026-12-08"));
    QCOMPARE(qs(lesson.getDiscipline()), QStringLiteral("Теория баз данных SQL"));
    QVERIFY(lesson.getType() == LessonType::Seminar);

    std::ostringstream out;
    out << lesson;
    QVERIFY(qs(out.str()).contains(QStringLiteral("Семинар")));
    QVERIFY(lesson.info().find("Теория баз данных SQL") != std::string::npos);
}

void TestCore::attendanceRecordValidation() {
    AttendanceRecord record(2, 4, AttendanceStatus::Present);
    QCOMPARE(record.getStudentId(), 2);
    QCOMPARE(record.getLessonId(), 4);
    QVERIFY(record.getStatus() == AttendanceStatus::Present);

    record.setStatus(AttendanceStatus::AbsentExcused);
    QVERIFY(record.getStatus() == AttendanceStatus::AbsentExcused);

    QVERIFY_EXCEPTION_THROWN(record.setStatus(static_cast<AttendanceStatus>(42)),
                             ValidationException);
    QVERIFY(record.getStatus() == AttendanceStatus::AbsentExcused);

    QVERIFY_EXCEPTION_THROWN(AttendanceRecord(0, 1, AttendanceStatus::Present),
                             ValidationException);
    QVERIFY_EXCEPTION_THROWN(AttendanceRecord(1, 0, AttendanceStatus::Present),
                             ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        AttendanceRecord(1, 1, static_cast<AttendanceStatus>(42)),
        ValidationException);

    std::ostringstream out;
    record.printInfo(out);
    QVERIFY(qs(out.str()).contains(QStringLiteral("уважительная причина")));
}

void TestCore::enumConversions() {
    QCOMPARE(qs(toString(LessonType::Lecture)), QStringLiteral("lecture"));
    QCOMPARE(qs(toString(LessonType::Seminar)), QStringLiteral("seminar"));
    QCOMPARE(qs(toString(LessonType::Laboratory)), QStringLiteral("laboratory"));
    QVERIFY(lessonTypeFromString(" Lecture ") == LessonType::Lecture);
    QVERIFY(lessonTypeFromString("seminar") == LessonType::Seminar);
    QVERIFY(lessonTypeFromString("lab") == LessonType::Laboratory);
    QCOMPARE(qs(toRussian(LessonType::Lecture)), QStringLiteral("Лекция"));
    QCOMPARE(qs(toRussian(LessonType::Seminar)), QStringLiteral("Семинар"));
    QCOMPARE(qs(toRussian(LessonType::Laboratory)), QStringLiteral("Лабораторная"));
    QVERIFY_EXCEPTION_THROWN(lessonTypeFromString("exam"), ValidationException);

    QCOMPARE(qs(toString(AttendanceStatus::Present)), QStringLiteral("present"));
    QCOMPARE(qs(toString(AttendanceStatus::AbsentExcused)),
             QStringLiteral("absent_excused"));
    QCOMPARE(qs(toString(AttendanceStatus::AbsentUnexcused)),
             QStringLiteral("absent_unexcused"));
    QVERIFY(attendanceStatusFromString(" PRESENT ") == AttendanceStatus::Present);
    QVERIFY(attendanceStatusFromString("excused") == AttendanceStatus::AbsentExcused);
    QVERIFY(attendanceStatusFromString("absent_unexcused") ==
            AttendanceStatus::AbsentUnexcused);
    QCOMPARE(qs(toRussian(AttendanceStatus::Present)),
             QStringLiteral("Присутствовал"));
    QVERIFY_EXCEPTION_THROWN(attendanceStatusFromString("late"), ValidationException);

    // Unknown enum values must not slip through.
    QVERIFY_EXCEPTION_THROWN(toString(static_cast<LessonType>(99)), ValidationException);
    QVERIFY_EXCEPTION_THROWN(toString(static_cast<AttendanceStatus>(99)),
                             ValidationException);
    QCOMPARE(qs(toRussian(static_cast<LessonType>(99))), QStringLiteral("Неизвестно"));
    QCOMPARE(qs(toRussian(static_cast<AttendanceStatus>(99))),
             QStringLiteral("Неизвестно"));
}

void TestCore::dateChecks() {
    QVERIFY(dates::isValidIsoDate("2024-02-29"));
    QVERIFY(dates::isValidIsoDate("2000-02-29"));
    QVERIFY(dates::isValidIsoDate("2026-12-31"));
    QVERIFY(!dates::isValidIsoDate("2025-02-29"));
    QVERIFY(!dates::isValidIsoDate("1900-02-29"));
    QVERIFY(!dates::isValidIsoDate("2026-04-31"));
    QVERIFY(!dates::isValidIsoDate("2026-13-01"));
    QVERIFY(!dates::isValidIsoDate("2026-12-00"));
    QVERIFY(!dates::isValidIsoDate("2026-4-01"));
    QVERIFY(!dates::isValidIsoDate("2026-1A-01"));
    QVERIFY(!dates::isValidIsoDate("2026-12-3X"));
    QVERIFY(!dates::isValidIsoDate("01.12.2026"));
    QVERIFY(!dates::isValidIsoDate("1899-12-31"));
    QVERIFY(!dates::isValidIsoDate("2201-01-01"));

    QVERIFY(dates::isInPeriod("2026-12-05", "2026-12-05", "2026-12-05"));
    QVERIFY(!dates::isInPeriod("2026-12-04", "2026-12-05", "2026-12-10"));
    QVERIFY(!dates::isInPeriod("2026-12-11", "2026-12-05", "2026-12-10"));
    QVERIFY(dates::isInPeriod("2026-12-05", "", ""));
    QVERIFY(dates::isInPeriod("2026-12-05", "", "2026-12-05"));
    QVERIFY(!dates::isInPeriod("2026-12-06", "", "2026-12-05"));
    QVERIFY(dates::isInPeriod("2026-12-05", "2026-12-05", ""));

    QVERIFY(dates::isValidIsoDate(dates::todayIso()));
}

void TestCore::validatorsCheckInput() {
    QCOMPARE(qs(validators::requireFullName("  Иванов Иван-Пётр  ")),
             QStringLiteral("Иванов Иван-Пётр"));
    QVERIFY_EXCEPTION_THROWN(validators::requireFullName("  "), ValidationException);
    QVERIFY_EXCEPTION_THROWN(validators::requireFullName("Иван 2"), ValidationException);
    QVERIFY_EXCEPTION_THROWN(validators::requireFullName("Иван\nИванов"),
                             ValidationException);

    QCOMPARE(qs(validators::requireGroupNumber(" 25942/1 ")),
             QStringLiteral("25942/1"));
    QVERIFY_EXCEPTION_THROWN(validators::requireGroupNumber("259 42"),
                             ValidationException);
    QVERIFY_EXCEPTION_THROWN(validators::requireGroupNumber("-"), ValidationException);

    QCOMPARE(qs(validators::requireIsoDate(" 2026-12-07 ")),
             QStringLiteral("2026-12-07"));
    QVERIFY_EXCEPTION_THROWN(validators::requireIsoDate("2026-02-30"),
                             ValidationException);

    QCOMPARE(validators::requirePositiveId(5, "ID"), 5);
    QVERIFY_EXCEPTION_THROWN(validators::requirePositiveId(0, "ID"),
                             ValidationException);

    QVERIFY(validators::optionalText("   ", "Тема", 10).empty());
    QCOMPARE(qs(validators::optionalText("  SQL  ", "Тема", 10)),
             QStringLiteral("SQL"));
    QVERIFY_EXCEPTION_THROWN(validators::optionalText("abcdefghijk", "Тема", 10),
                             ValidationException);
    QVERIFY_EXCEPTION_THROWN(validators::optionalText("a\tb", "Тема", 10),
                             ValidationException);

    QCOMPARE(qs(validators::requireFullName("Ivan Petrov")),
             QStringLiteral("Ivan Petrov"));
    QVERIFY_EXCEPTION_THROWN(validators::requireFullName("---"), ValidationException);
    QCOMPARE(qs(validators::requireGroupNumber("Группа-1")),
             QStringLiteral("Группа-1"));
    QVERIFY_EXCEPTION_THROWN(validators::requireGroupNumber("---"),
                             ValidationException);

    validators::requirePeriod("", "");
    validators::requirePeriod("2026-12-01", "2026-12-10");
    validators::requirePeriod("2026-12-01", "");
    QVERIFY_EXCEPTION_THROWN(validators::requirePeriod("2026-12-10", "2026-12-01"),
                             ValidationException);
    QVERIFY_EXCEPTION_THROWN(validators::requirePeriod("2026-12-01", "bad"),
                             ValidationException);
}

void TestCore::textHelpers() {
    QCOMPARE(qs(text::trim("  abc \t\n")), QStringLiteral("abc"));
    QVERIFY(text::isBlank(" \t "));
    QVERIFY(!text::isBlank(" a "));
    QCOMPARE(static_cast<int>(text::utf8Length("Иван")), 4);
    QCOMPARE(static_cast<int>(text::utf8Length("abc")), 3);
    QCOMPARE(qs(text::utf8Truncate("Иванов", 4)), QStringLiteral("Иван"));
    QCOMPARE(qs(text::utf8Truncate("abc", 10)), QStringLiteral("abc"));
    QCOMPARE(qs(text::padRight("Иван", 6)), QStringLiteral("Иван  "));
    QCOMPARE(qs(text::padLeft("7", 3)), QStringLiteral("  7"));
    QCOMPARE(qs(text::padRight("Иванов", 5)), QStringLiteral("Ив..."));
    QCOMPARE(qs(text::padRight("Иванов", 3)), QStringLiteral("Ива"));
    QCOMPARE(qs(text::padLeft("abc", 3)), QStringLiteral("abc"));
    QCOMPARE(qs(text::padLeft("abcdef", 4)), QStringLiteral("a..."));
    QCOMPARE(qs(text::formatDouble(75.0, 2)), QStringLiteral("75.00"));
    QCOMPARE(qs(text::formatDouble(100.0 / 3.0, 2)), QStringLiteral("33.33"));
}

void TestCore::factoryCreatesEntities() {
    const EducationalEntityFactory factory;

    const auto student = factory.createStudent(1, "Иванов Иван Иванович", "25943");
    const auto teacher = factory.createTeacher(2, "Петров Пётр Петрович", "Кафедра", "доцент");
    const auto subject = factory.createSubject(3, "Операционные системы");
    const auto lesson = factory.createLesson(
        4, "2026-12-08", "Операционные системы", "Тема",
        LessonType::Seminar, "25943", teacher->getId());

    QVERIFY(student != nullptr);
    QVERIFY(teacher != nullptr);
    QVERIFY(subject != nullptr);
    QVERIFY(lesson != nullptr);
    QCOMPARE(student->getId(), 1);
    QVERIFY(dynamic_cast<Student*>(student.get()) != nullptr);
    QVERIFY(dynamic_cast<Teacher*>(teacher.get()) != nullptr);
    QCOMPARE(lesson->getTeacherId(), 2);
    QVERIFY(lesson->getType() == LessonType::Seminar);
    QCOMPARE(qs(subject->getName()), QStringLiteral("Операционные системы"));

    QVERIFY_EXCEPTION_THROWN(factory.createStudent(0, "Иванов Иван", "25943"),
                             ValidationException);
    QVERIFY_EXCEPTION_THROWN(factory.createLesson(1, "bad", "ОС", "", LessonType::Lecture,
                                                  "25943", 1),
                             ValidationException);
}

QTEST_GUILESS_MAIN(TestCore)
#include "test_core.moc"
