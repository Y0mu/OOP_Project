#include <QtTest/QtTest>

#include "core/Exceptions.h"
#include "database/DatabaseManager.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "factory/EducationalEntityFactory.h"
#include "storage/IDataStorage.h"

#include <memory>

using namespace attendance;

namespace {

QString qs(const std::string& value) {
    return QString::fromStdString(value);
}

class FakeStorage final : public IDataStorage {
public:
    bool exists() const override {
        return saved;
    }

    DatabaseSnapshot load() const override {
        return snapshot;
    }

    void save(const DatabaseSnapshot& value) const override {
        snapshot = value;
        saved = true;
    }

    mutable DatabaseSnapshot snapshot;
    mutable bool saved = false;
};

class TrackingFactory final : public IEntityFactory {
public:
    std::shared_ptr<Student> createStudent(
        int id,
        const std::string& fullName,
        const std::string& groupNumber) const override {
        ++studentCalls;
        return inner_.createStudent(id, fullName, groupNumber);
    }

    std::shared_ptr<Teacher> createTeacher(
        int id,
        const std::string& fullName,
        const std::string& department,
        const std::string& position) const override {
        ++teacherCalls;
        return inner_.createTeacher(id, fullName, department, position);
    }

    std::shared_ptr<Lesson> createLesson(
        int id,
        const std::string& date,
        const std::string& discipline,
        const std::string& topic,
        LessonType type,
        const std::string& groupNumber,
        int teacherId) const override {
        ++lessonCalls;
        return inner_.createLesson(id, date, discipline, topic, type,
                                   groupNumber, teacherId);
    }

    std::shared_ptr<Subject> createSubject(
        int id,
        const std::string& name) const override {
        ++subjectCalls;
        return inner_.createSubject(id, name);
    }

    mutable int studentCalls = 0;
    mutable int teacherCalls = 0;
    mutable int subjectCalls = 0;
    mutable int lessonCalls = 0;

private:
    EducationalEntityFactory inner_;
};

DatabaseSnapshot validSnapshot() {
    DatabaseSnapshot snapshot;
    snapshot.teachers.push_back(TeacherData{
        1, "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор"});
    snapshot.students.push_back(StudentData{1, "Иванов Иван", "25943"});
    snapshot.subjects.push_back(SubjectData{1, "Операционные системы"});
    snapshot.lessons.push_back(LessonData{
        1, "2026-12-07", "Операционные системы", "Лекция",
        LessonType::Lecture, "25943", 1});
    snapshot.attendance.push_back(
        AttendanceData{1, 1, AttendanceStatus::Present});
    return snapshot;
}

} // namespace

class TestDatabase : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();

    void factoryAndStorageAccessors();
    void collectionAccessorsAndMissingLookups();
    void studentCrud();
    void teacherAndSubjectRules();
    void lessonRules();
    void attendanceRules();
    void groupChangeGuards();
    void saveAndLoadThroughManager();
    void loadRejectsBrokenSnapshot();

private:
    FakeStorage* storage_ = nullptr;
};

void TestDatabase::initTestCase() {
    auto& database = DatabaseManager::getInstance();

    // A new manager has no storage yet.
    QVERIFY(!database.hasStorage());
    QVERIFY_EXCEPTION_THROWN(database.getStorage(), StorageException);
    QVERIFY_EXCEPTION_THROWN(database.save(), StorageException);
    QVERIFY_EXCEPTION_THROWN(database.load(), StorageException);
    QVERIFY_EXCEPTION_THROWN(database.setStorage(nullptr), ValidationException);
    QVERIFY(!database.hasStorage());
    QVERIFY_EXCEPTION_THROWN(database.setFactory(nullptr), ValidationException);
    database.setFactory(std::make_shared<EducationalEntityFactory>());
}

void TestDatabase::init() {
    auto& database = DatabaseManager::getInstance();
    database.clear();
    database.setFactory(std::make_shared<EducationalEntityFactory>());

    auto storage = std::make_unique<FakeStorage>();
    storage_ = storage.get();
    database.setStorage(std::move(storage));
}

void TestDatabase::factoryAndStorageAccessors() {
    auto& database = DatabaseManager::getInstance();

    QVERIFY(database.hasStorage());
    const IDataStorage* expected = storage_;
    QCOMPARE(&database.getStorage(), expected);

    QVERIFY_EXCEPTION_THROWN(database.setStorage(nullptr), ValidationException);
    QVERIFY(database.hasStorage());
    QCOMPARE(&database.getStorage(), expected);

    auto factory = std::make_shared<TrackingFactory>();
    database.setFactory(factory);

    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    const auto student = database.addStudent("Иванов Иван Иванович", "25943");
    const auto subject = database.addSubject("Операционные системы");
    database.addLesson("2026-12-07", subject->getName(), "Лекция",
                       LessonType::Lecture, student->getGroupNumber(),
                       teacher->getId());

    QCOMPARE(factory->teacherCalls, 1);
    QCOMPARE(factory->studentCalls, 1);
    QCOMPARE(factory->subjectCalls, 1);
    QCOMPARE(factory->lessonCalls, 1);

    // A failed factory change keeps the current factory.
    QVERIFY_EXCEPTION_THROWN(database.setFactory(nullptr), ValidationException);
    database.addStudent("Петров Пётр Петрович", "25943");
    QCOMPARE(factory->studentCalls, 2);
}

void TestDatabase::collectionAccessorsAndMissingLookups() {
    auto& database = DatabaseManager::getInstance();

    QVERIFY_EXCEPTION_THROWN(database.findTeacher(99), NotFoundException);
    QVERIFY_EXCEPTION_THROWN(database.findSubject(99), NotFoundException);

    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    const auto subject = database.addSubject("Операционные системы");
    const auto student = database.addStudent("Иванов Иван Иванович", "25943");
    const auto lesson = database.addLesson(
        "2026-12-07", subject->getName(), "Лекция",
        LessonType::Lecture, student->getGroupNumber(), teacher->getId());
    database.markAttendance(student->getId(), lesson->getId(),
                            AttendanceStatus::AbsentExcused);

    const auto& students = database.getStudents();
    QCOMPARE(static_cast<int>(students.size()), 1);
    QCOMPARE(students.at(student->getId()).get(), student.get());

    const auto& lessons = database.getLessons();
    QCOMPARE(static_cast<int>(lessons.size()), 1);
    QCOMPARE(lessons.at(lesson->getId()).get(), lesson.get());

    const auto& teachers = database.getTeachers();
    QCOMPARE(static_cast<int>(teachers.size()), 1);
    QCOMPARE(qs(teachers.at(teacher->getId())->getFullName()),
             QStringLiteral("Иртегов Дмитрий Валентинович"));

    const auto& subjects = database.getSubjects();
    QCOMPARE(static_cast<int>(subjects.size()), 1);
    QCOMPARE(qs(subjects.at(subject->getId())->getName()),
             QStringLiteral("Операционные системы"));

    const auto& records = database.getAttendanceRecords();
    QCOMPARE(static_cast<int>(records.size()), 1);
    const AttendanceRecord& record =
        records.at(std::make_pair(student->getId(), lesson->getId()));
    QCOMPARE(record.getStudentId(), student->getId());
    QCOMPARE(record.getLessonId(), lesson->getId());
    QVERIFY(record.getStatus() == AttendanceStatus::AbsentExcused);
}

void TestDatabase::studentCrud() {
    auto& database = DatabaseManager::getInstance();

    const auto first = database.addStudent("Иванов Иван Иванович", "25943");
    const auto second = database.addStudent("Петров Пётр Петрович", "25943");

    QCOMPARE(first->getId(), 1);
    QCOMPARE(second->getId(), 2);
    QCOMPARE(static_cast<int>(database.studentCount()), 2);
    QVERIFY(database.hasStudent(1));
    QVERIFY(!database.hasStudent(3));
    QCOMPARE(qs(database.findStudent(2)->getFullName()),
             QStringLiteral("Петров Пётр Петрович"));

    database.updateStudent(1, "Сидоров Сидор Сидорович", "25942");
    QCOMPARE(qs(database.findStudent(1)->getFullName()),
             QStringLiteral("Сидоров Сидор Сидорович"));
    QCOMPARE(qs(database.findStudent(1)->getGroupNumber()), QStringLiteral("25942"));
    QCOMPARE(database.findStudent(1).get(), first.get());

    database.removeStudent(2);
    QVERIFY(!database.hasStudent(2));
    QVERIFY_EXCEPTION_THROWN(database.findStudent(2), NotFoundException);
    QVERIFY_EXCEPTION_THROWN(database.removeStudent(2), NotFoundException);

    // Ids of removed students are not used again.
    const auto third = database.addStudent("Смирнова Анна Павловна", "25942");
    QCOMPARE(third->getId(), 3);

    // A failed add must not take an id.
    QVERIFY_EXCEPTION_THROWN(database.addStudent("123", "25942"), ValidationException);
    const auto fourth = database.addStudent("Кузнецов Олег Ильич", "25942");
    QCOMPARE(fourth->getId(), 4);

    QVERIFY_EXCEPTION_THROWN(database.updateStudent(1, "", "25942"),
                             ValidationException);
    QCOMPARE(qs(database.findStudent(1)->getFullName()),
             QStringLiteral("Сидоров Сидор Сидорович"));
    QVERIFY_EXCEPTION_THROWN(database.updateStudent(99, "Иванов Иван", "25942"),
                             NotFoundException);
}

void TestDatabase::teacherAndSubjectRules() {
    auto& database = DatabaseManager::getInstance();

    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    QCOMPARE(teacher->getId(), 1);

    database.updateTeacher(1, "Иртегов Дмитрий Валентинович", "Кафедра ИТ", "доцент");
    QCOMPARE(qs(database.findTeacher(1)->getDepartment()), QStringLiteral("Кафедра ИТ"));
    QCOMPARE(qs(database.findTeacher(1)->getPosition()), QStringLiteral("доцент"));

    QVERIFY_EXCEPTION_THROWN(
        database.addTeacher("А", "Кафедра", "доцент"), ValidationException);
    const auto secondTeacher = database.addTeacher(
        "Козулин Игорь Александрович", "Кафедра", "старший преподаватель");
    QCOMPARE(secondTeacher->getId(), 2);

    QVERIFY_EXCEPTION_THROWN(database.removeTeacher(99), NotFoundException);
    database.removeTeacher(2);
    QVERIFY(!database.hasTeacher(2));

    const auto databases = database.addSubject("Теория баз данных SQL");
    const auto systems = database.addSubject("Операционные системы");
    QCOMPARE(databases->getId(), 1);
    QCOMPARE(systems->getId(), 2);

    QVERIFY_EXCEPTION_THROWN(database.addSubject(" Теория баз данных SQL "),
                             DuplicateException);
    QCOMPARE(static_cast<int>(database.subjectCount()), 2);

    const auto lesson = database.addLesson(
        "2026-12-08", "Теория баз данных SQL", "Семинар",
        LessonType::Seminar, "25943", teacher->getId());

    database.updateSubject(databases->getId(), "Базы данных");
    QCOMPARE(qs(database.findSubject(databases->getId())->getName()),
             QStringLiteral("Базы данных"));
    // Lessons keep the subject name as text, so they follow the rename.
    QCOMPARE(qs(lesson->getDiscipline()), QStringLiteral("Базы данных"));

    QVERIFY_EXCEPTION_THROWN(database.updateSubject(systems->getId(), "Базы данных"),
                             DuplicateException);
    QCOMPARE(qs(systems->getName()), QStringLiteral("Операционные системы"));

    // A teacher and a subject that are used by a lesson cannot be removed.
    QVERIFY_EXCEPTION_THROWN(database.removeTeacher(teacher->getId()),
                             ValidationException);
    QVERIFY_EXCEPTION_THROWN(database.removeSubject(databases->getId()),
                             ValidationException);

    database.removeSubject(systems->getId());
    QVERIFY(!database.hasSubject(systems->getId()));
    QVERIFY_EXCEPTION_THROWN(database.removeSubject(99), NotFoundException);

    database.removeLesson(lesson->getId());
    database.removeSubject(databases->getId());
    database.removeTeacher(teacher->getId());
    QVERIFY(!database.hasSubject(databases->getId()));
    QVERIFY(!database.hasTeacher(teacher->getId()));
}

void TestDatabase::lessonRules() {
    auto& database = DatabaseManager::getInstance();
    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");

    QVERIFY_EXCEPTION_THROWN(
        database.addLesson("2026-12-07", "ОС", "Тема", LessonType::Lecture,
                           "25943", 99),
        NotFoundException);

    const auto first = database.addLesson(
        "2026-12-07", "Операционные системы", "Лекция 1",
        LessonType::Lecture, "25943", teacher->getId());
    QCOMPARE(first->getId(), 1);

    QVERIFY_EXCEPTION_THROWN(
        database.addLesson("2026-02-30", "ОС", "Тема", LessonType::Lecture,
                           "25943", teacher->getId()),
        ValidationException);

    const auto second = database.addLesson(
        "2026-12-09", "Операционные системы", "",
        LessonType::Laboratory, "25943", teacher->getId());
    QCOMPARE(second->getId(), 2);
    QVERIFY(second->getTopic().empty());

    database.updateLesson(1, "2026-12-08", "Базы данных", "Новая тема",
                          LessonType::Seminar, "25942", teacher->getId());
    QCOMPARE(qs(first->getDate()), QStringLiteral("2026-12-08"));
    QCOMPARE(qs(first->getDiscipline()), QStringLiteral("Базы данных"));
    QCOMPARE(qs(first->getTopic()), QStringLiteral("Новая тема"));
    QVERIFY(first->getType() == LessonType::Seminar);
    QCOMPARE(qs(first->getGroupNumber()), QStringLiteral("25942"));

    QVERIFY_EXCEPTION_THROWN(
        database.updateLesson(1, "bad", "Базы данных", "Тема",
                              LessonType::Seminar, "25942", teacher->getId()),
        ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        database.updateLesson(1, "2026-12-08", "Базы данных", "Тема",
                              LessonType::Seminar, "25942", 99),
        NotFoundException);
    QVERIFY_EXCEPTION_THROWN(
        database.updateLesson(99, "2026-12-08", "Базы данных", "Тема",
                              LessonType::Seminar, "25942", teacher->getId()),
        NotFoundException);
    QVERIFY_EXCEPTION_THROWN(database.removeLesson(99), NotFoundException);

    database.removeLesson(1);
    QVERIFY(!database.hasLesson(1));
    QCOMPARE(static_cast<int>(database.lessonCount()), 1);
}

void TestDatabase::attendanceRules() {
    auto& database = DatabaseManager::getInstance();
    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    const auto first = database.addStudent("Иванов Иван Иванович", "25943");
    const auto second = database.addStudent("Петров Пётр Петрович", "25942");

    const auto firstLesson = database.addLesson(
        "2026-12-07", "ОС", "Лекция", LessonType::Lecture,
        "25943", teacher->getId());
    const auto secondLesson = database.addLesson(
        "2026-12-08", "ОС", "Лекция", LessonType::Lecture,
        "25942", teacher->getId());

    QVERIFY(!database.hasAttendance(first->getId(), firstLesson->getId()));
    database.markAttendance(first->getId(), firstLesson->getId(),
                            AttendanceStatus::Present);
    QVERIFY(database.hasAttendance(first->getId(), firstLesson->getId()));
    QVERIFY(database.getAttendanceStatus(first->getId(), firstLesson->getId()) ==
            AttendanceStatus::Present);

    // A second mark for the same pair updates the status.
    database.markAttendance(first->getId(), firstLesson->getId(),
                            AttendanceStatus::AbsentExcused);
    QCOMPARE(static_cast<int>(database.attendanceCount()), 1);
    QVERIFY(database.getAttendanceStatus(first->getId(), firstLesson->getId()) ==
            AttendanceStatus::AbsentExcused);

    // A student cannot be marked on a lesson of another group.
    QVERIFY_EXCEPTION_THROWN(
        database.markAttendance(second->getId(), firstLesson->getId(),
                                AttendanceStatus::Present),
        ValidationException);
    QVERIFY_EXCEPTION_THROWN(
        database.markAttendance(99, firstLesson->getId(), AttendanceStatus::Present),
        NotFoundException);
    QVERIFY_EXCEPTION_THROWN(
        database.markAttendance(first->getId(), 99, AttendanceStatus::Present),
        NotFoundException);
    QVERIFY_EXCEPTION_THROWN(
        database.getAttendanceStatus(second->getId(), firstLesson->getId()),
        NotFoundException);
    QVERIFY_EXCEPTION_THROWN(
        database.removeAttendance(second->getId(), firstLesson->getId()),
        NotFoundException);

    database.markAttendance(second->getId(), secondLesson->getId(),
                            AttendanceStatus::AbsentUnexcused);
    QCOMPARE(static_cast<int>(database.attendanceCount()), 2);

    database.removeAttendance(second->getId(), secondLesson->getId());
    QVERIFY(!database.hasAttendance(second->getId(), secondLesson->getId()));
    QCOMPARE(static_cast<int>(database.attendanceCount()), 1);
    database.markAttendance(second->getId(), secondLesson->getId(),
                            AttendanceStatus::AbsentUnexcused);

    // Marks go away together with a lesson or a student.
    database.removeLesson(firstLesson->getId());
    QVERIFY(!database.hasAttendance(first->getId(), firstLesson->getId()));
    QCOMPARE(static_cast<int>(database.attendanceCount()), 1);

    database.removeStudent(second->getId());
    QCOMPARE(static_cast<int>(database.attendanceCount()), 0);

    QVERIFY_EXCEPTION_THROWN(
        database.removeAttendance(first->getId(), firstLesson->getId()),
        NotFoundException);
}

void TestDatabase::groupChangeGuards() {
    auto& database = DatabaseManager::getInstance();
    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    const auto marked = database.addStudent("Иванов Иван Иванович", "25943");
    const auto free = database.addStudent("Петров Пётр Петрович", "25943");

    const auto markedLesson = database.addLesson(
        "2026-12-07", "ОС", "Лекция", LessonType::Lecture,
        "25943", teacher->getId());
    const auto freeLesson = database.addLesson(
        "2026-12-08", "ОС", "Лекция", LessonType::Lecture,
        "25943", teacher->getId());

    database.markAttendance(marked->getId(), markedLesson->getId(),
                            AttendanceStatus::Present);

    // A student with marks cannot move to another group.
    QVERIFY_EXCEPTION_THROWN(
        database.updateStudent(marked->getId(), "Иванов Иван Иванович", "25942"),
        ValidationException);
    QCOMPARE(qs(marked->getGroupNumber()), QStringLiteral("25943"));

    database.updateStudent(free->getId(), "Петров Пётр Петрович", "25942");
    QCOMPARE(qs(free->getGroupNumber()), QStringLiteral("25942"));

    // A lesson with marks cannot move to another group.
    QVERIFY_EXCEPTION_THROWN(
        database.updateLesson(markedLesson->getId(), "2026-12-07", "ОС", "Лекция",
                              LessonType::Lecture, "25942", teacher->getId()),
        ValidationException);
    QCOMPARE(qs(markedLesson->getGroupNumber()), QStringLiteral("25943"));

    database.updateLesson(freeLesson->getId(), "2026-12-08", "ОС", "Лекция",
                          LessonType::Lecture, "25942", teacher->getId());
    QCOMPARE(qs(freeLesson->getGroupNumber()), QStringLiteral("25942"));
}

void TestDatabase::saveAndLoadThroughManager() {
    auto& database = DatabaseManager::getInstance();
    const auto teacher = database.addTeacher(
        "Иртегов Дмитрий Валентинович", "Кафедра систем", "профессор");
    const auto student = database.addStudent("Иванов Иван Иванович", "25943");
    const auto subject = database.addSubject("Операционные системы");
    const auto lesson = database.addLesson(
        "2026-12-08", "Операционные системы", "Семинар",
        LessonType::Seminar, "25943", teacher->getId());
    database.markAttendance(student->getId(), lesson->getId(),
                            AttendanceStatus::AbsentExcused);

    database.save();
    QVERIFY(storage_->saved);
    QCOMPARE(static_cast<int>(storage_->snapshot.students.size()), 1);
    QCOMPARE(static_cast<int>(storage_->snapshot.teachers.size()), 1);
    QCOMPARE(static_cast<int>(storage_->snapshot.subjects.size()), 1);
    QCOMPARE(static_cast<int>(storage_->snapshot.lessons.size()), 1);
    QCOMPARE(static_cast<int>(storage_->snapshot.attendance.size()), 1);
    QVERIFY(storage_->snapshot.attendance[0].status ==
            AttendanceStatus::AbsentExcused);

    database.clear();
    QCOMPARE(static_cast<int>(database.studentCount()), 0);

    database.load();
    QCOMPARE(static_cast<int>(database.studentCount()), 1);
    QCOMPARE(static_cast<int>(database.teacherCount()), 1);
    QCOMPARE(static_cast<int>(database.subjectCount()), 1);
    QCOMPARE(static_cast<int>(database.lessonCount()), 1);
    QCOMPARE(static_cast<int>(database.attendanceCount()), 1);
    QCOMPARE(qs(database.findStudent(1)->getFullName()),
             QStringLiteral("Иванов Иван Иванович"));
    QCOMPARE(qs(database.findTeacher(1)->getDepartment()),
             QStringLiteral("Кафедра систем"));
    QCOMPARE(qs(database.findSubject(1)->getName()),
             QStringLiteral("Операционные системы"));
    QCOMPARE(qs(database.findLesson(1)->getTopic()), QStringLiteral("Семинар"));
    QVERIFY(database.findLesson(1)->getType() == LessonType::Seminar);
    QVERIFY(database.getAttendanceStatus(1, 1) == AttendanceStatus::AbsentExcused);

    // New ids continue after the loaded ones.
    const auto nextStudent = database.addStudent("Петров Пётр Петрович", "25943");
    const auto nextLesson = database.addLesson(
        "2026-12-09", "Операционные системы", "", LessonType::Lecture,
        "25943", 1);
    QCOMPARE(nextStudent->getId(), 2);
    QCOMPARE(nextLesson->getId(), 2);
}

void TestDatabase::loadRejectsBrokenSnapshot() {
    auto& database = DatabaseManager::getInstance();
    database.addStudent("Старый Студент", "25943");

    const auto expectStorageError = [&database, this](const DatabaseSnapshot& snapshot) {
        storage_->snapshot = snapshot;
        QVERIFY_EXCEPTION_THROWN(database.load(), StorageException);
        // Old data stays if the snapshot was not loaded completely.
        QCOMPARE(static_cast<int>(database.studentCount()), 1);
        QCOMPARE(qs(database.findStudent(1)->getFullName()),
                 QStringLiteral("Старый Студент"));
        QCOMPARE(static_cast<int>(database.teacherCount()), 0);
        QCOMPARE(static_cast<int>(database.lessonCount()), 0);
        QCOMPARE(static_cast<int>(database.attendanceCount()), 0);
    };

    DatabaseSnapshot snapshot = validSnapshot();

    snapshot.students.push_back(StudentData{1, "Петров Пётр", "25943"});
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.teachers.push_back(TeacherData{
        1, "Петров Пётр Петрович", "Кафедра ИТ", "доцент"});
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.subjects.push_back(SubjectData{1, "Базы данных"});
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.lessons.push_back(LessonData{
        1, "2026-12-08", "Операционные системы", "Семинар",
        LessonType::Seminar, "25943", 1});
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.attendance.push_back(AttendanceData{1, 1, AttendanceStatus::Present});
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.attendance.push_back(AttendanceData{99, 1, AttendanceStatus::Present});
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.attendance.push_back(AttendanceData{1, 99, AttendanceStatus::Present});
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.lessons[0].groupNumber = "25942";
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.lessons[0].teacherId = 99;
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.students[0].fullName = "А";
    expectStorageError(snapshot);

    snapshot = validSnapshot();
    snapshot.lessons[0].date = "2026-02-30";
    expectStorageError(snapshot);
}

QTEST_GUILESS_MAIN(TestDatabase)
#include "test_database.moc"
