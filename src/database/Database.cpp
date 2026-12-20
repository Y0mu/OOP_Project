#include "database/Database.h"
#include <QDate>
#include <QDir>
#include <QFileInfo>
#include <QMetaType>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <algorithm>
#include <functional>
#include <iterator>
#include <stdexcept>

namespace attendance {
namespace {

const char* kConnection = "attendance";

const char* kSchema[] = {
    "CREATE TABLE IF NOT EXISTS teachers (id INTEGER PRIMARY KEY, full_name TEXT NOT NULL,"
    " department TEXT NOT NULL, position TEXT NOT NULL)",
    "CREATE TABLE IF NOT EXISTS students (id INTEGER PRIMARY KEY, full_name TEXT NOT NULL,"
    " group_number TEXT NOT NULL)",
    "CREATE TABLE IF NOT EXISTS subjects (id INTEGER PRIMARY KEY, name TEXT NOT NULL)",
    "CREATE TABLE IF NOT EXISTS lessons (id INTEGER PRIMARY KEY, date TEXT NOT NULL,"
    " discipline TEXT NOT NULL, topic TEXT NOT NULL, type TEXT NOT NULL,"
    " group_number TEXT NOT NULL,"
    " teacher_id INTEGER REFERENCES teachers(id) ON DELETE SET NULL)",
    "CREATE TABLE IF NOT EXISTS attendance ("
    " student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE CASCADE,"
    " lesson_id INTEGER NOT NULL REFERENCES lessons(id) ON DELETE CASCADE,"
    " status TEXT NOT NULL, PRIMARY KEY (student_id, lesson_id))",
    "CREATE INDEX IF NOT EXISTS idx_students_group ON students(group_number)",
    "CREATE INDEX IF NOT EXISTS idx_lessons_group ON lessons(group_number, date)",
    "CREATE INDEX IF NOT EXISTS idx_attendance_lesson ON attendance(lesson_id)",
};

template <typename T>
int nextId(const QVector<T>& items) {
    int id = 1;
    for (const T& item : items) id = std::max(id, item.id + 1);
    return id;
}

template <typename T>
T* findById(QVector<T>& items, int id) {
    for (T& item : items)
        if (item.id == id) return &item;
    return nullptr;
}

template <typename T>
const T* findById(const QVector<T>& items, int id) {
    for (const T& item : items)
        if (item.id == id) return &item;
    return nullptr;
}
QString trimmed(const QString& text) {
    const QString result = text.trimmed();
    return result.isNull() ? QStringLiteral("") : result;
}
template <typename T, typename Binder>
bool saveRows(QSqlQuery& query, const QString& sql, const QVector<T>& items, Binder bind,
              const std::function<bool()>& failSql) {
    if (!query.prepare(sql)) return failSql();
    for (const T& item : items) {
        bind(query, item);
        if (!query.exec()) return failSql();
        query.finish();
    }
    return true;
}
bool teacherColumnNotNull(QSqlQuery& query) {
    if (!query.exec(QStringLiteral("PRAGMA table_info(lessons)"))) return false;
    while (query.next()) {
        if (query.value(1).toString() == QStringLiteral("teacher_id"))
            return query.value(3).toInt() == 1;
    }
    return false;
}
} // namespace
Database& Database::instance() {
    static Database database;
    return database;
}
bool Database::fail(const QString& message) {
    error_ = message;
    return false;
}
bool Database::open(const QString& path) {
    error_.clear();
    if (QSqlDatabase::contains(kConnection)) {
        {
            QSqlDatabase old = QSqlDatabase::database(kConnection, false);
            if (old.isOpen()) old.close();
        }
        QSqlDatabase::removeDatabase(kConnection);
    }
    const QFileInfo info(path);
    if (!info.absolutePath().isEmpty()) QDir().mkpath(info.absolutePath());
    QSqlDatabase database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnection);
    database.setDatabaseName(path);
    if (!database.open()) {
        return fail(QStringLiteral("Не удалось открыть базу данных: ") +
                    database.lastError().text());
    }
    QSqlQuery query(database);
    query.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    for (const char* statement : kSchema) {
        if (!query.exec(QString::fromUtf8(statement))) {
            return fail(QStringLiteral("Ошибка базы данных: ") + query.lastError().text());
        }
    }
    // Old databases had NOT NULL on lessons.teacher_id: rebuild the table
    // so a deleted teacher's lessons can keep teacher_id = NULL.
    if (teacherColumnNotNull(query)) {
        query.exec(QStringLiteral("PRAGMA foreign_keys = OFF"));
        database.transaction();
        query.exec(QStringLiteral("CREATE TABLE lessons_new (id INTEGER PRIMARY KEY,"
                                  " date TEXT NOT NULL, discipline TEXT NOT NULL,"
                                  " topic TEXT NOT NULL, type TEXT NOT NULL,"
                                  " group_number TEXT NOT NULL,"
                                  " teacher_id INTEGER REFERENCES teachers(id) ON DELETE SET NULL)"));
        query.exec(QStringLiteral("INSERT INTO lessons_new SELECT id, date, discipline, topic,"
                                  " type, group_number, teacher_id FROM lessons"));
        query.exec(QStringLiteral("DROP TABLE lessons"));
        query.exec(QStringLiteral("ALTER TABLE lessons_new RENAME TO lessons"));
        query.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_lessons_group"
                                  " ON lessons(group_number, date)"));
        database.commit();
        query.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    }
    return load();
}
bool Database::load() {
    students_.clear();
    teachers_.clear();
    subjects_.clear();
    lessons_.clear();
    attendance_.clear();
    QSqlQuery query(QSqlDatabase::database(kConnection, false));
    const std::function<bool()> failQuery = [this, &query]() {
        return fail(query.lastError().text());
    };
    if (!query.exec(QStringLiteral("SELECT id, full_name, group_number FROM students ORDER BY id")))
        return failQuery();
    while (query.next()) {
        students_.append(Student{{query.value(0).toInt(), query.value(1).toString()},
                                 query.value(2).toString()});
    }
    if (!query.exec(QStringLiteral("SELECT id, full_name, department, position FROM teachers ORDER BY id")))
        return failQuery();
    while (query.next()) {
        teachers_.append(Teacher{{query.value(0).toInt(), query.value(1).toString()},
                                 query.value(2).toString(), query.value(3).toString()});
    }
    if (!query.exec(QStringLiteral("SELECT id, name FROM subjects ORDER BY id"))) return failQuery();
    while (query.next()) subjects_.append(Subject{query.value(0).toInt(), query.value(1).toString()});
    if (!query.exec(QStringLiteral("SELECT id, date, discipline, topic, type, group_number, "
                                   "teacher_id FROM lessons ORDER BY id")))
        return failQuery();
    while (query.next()) {
        Lesson lesson;
        lesson.id = query.value(0).toInt();
        lesson.date = query.value(1).toString();
        lesson.discipline = query.value(2).toString();
        lesson.topic = query.value(3).toString();
        lesson.group = query.value(5).toString();
        lesson.teacherId = query.value(6).toInt();
        try {
            lesson.type = lessonTypeFromString(query.value(4).toString());
        } catch (const std::invalid_argument&) {
            return fail(QStringLiteral("Повреждён тип занятия (ID=%1).").arg(lesson.id));
        }
        lessons_.append(lesson);
    }
    if (!query.exec(QStringLiteral("SELECT student_id, lesson_id, status FROM attendance")))
        return failQuery();
    while (query.next()) {
        try {
            attendance_.insert({query.value(0).toInt(), query.value(1).toInt()},
                               attendanceStatusFromString(query.value(2).toString()));
        } catch (const std::invalid_argument&) {
            return fail(QStringLiteral("Повреждён статус посещаемости."));
        }
    }
    return true;
}
bool Database::persist() {
    QSqlDatabase database = QSqlDatabase::database(kConnection, false);
    if (!database.isOpen()) return fail(QStringLiteral("База данных не открыта."));
    if (!database.transaction()) return fail(database.lastError().text());
    QSqlQuery query(database);
    const std::function<bool()> failSql = [this, &database, &query]() {
        const QString message = query.lastError().text();
        database.rollback();
        return fail(message);
    };
    const char* tables[] = {"attendance", "lessons", "students", "teachers", "subjects"};
    for (const char* table : tables) {
        if (!query.exec(QStringLiteral("DELETE FROM ") + table)) return failSql();
    }
    if (!saveRows(query, QStringLiteral("INSERT INTO subjects (id, name) VALUES (?, ?)"),
                  subjects_, [](QSqlQuery& q, const Subject& s) {
                      q.addBindValue(s.id);
                      q.addBindValue(s.name);
                  }, failSql))
        return false;
    if (!saveRows(query, QStringLiteral("INSERT INTO teachers (id, full_name, department, position) "
                                        "VALUES (?, ?, ?, ?)"),
                  teachers_, [](QSqlQuery& q, const Teacher& t) {
                      q.addBindValue(t.id);
                      q.addBindValue(t.fullName);
                      q.addBindValue(t.department);
                      q.addBindValue(t.position);
                  }, failSql))
        return false;
    if (!saveRows(query, QStringLiteral("INSERT INTO students (id, full_name, group_number) "
                                        "VALUES (?, ?, ?)"),
                  students_, [](QSqlQuery& q, const Student& s) {
                      q.addBindValue(s.id);
                      q.addBindValue(s.fullName);
                      q.addBindValue(s.group);
                  }, failSql))
        return false;
    if (!saveRows(query, QStringLiteral("INSERT INTO lessons (id, date, discipline, topic, type, "
                                        "group_number, teacher_id) VALUES (?, ?, ?, ?, ?, ?, ?)"),
                  lessons_, [](QSqlQuery& q, const Lesson& l) {
                      q.addBindValue(l.id);
                      q.addBindValue(l.date);
                      q.addBindValue(l.discipline);
                      q.addBindValue(l.topic);
                      q.addBindValue(toString(l.type));
                      q.addBindValue(l.group);
                      q.addBindValue(l.teacherId > 0 ? QVariant(l.teacherId)
                                                     : QVariant(QMetaType::fromType<int>()));
                  }, failSql))
        return false;
    if (!query.prepare(QStringLiteral(
            "INSERT INTO attendance (student_id, lesson_id, status) VALUES (?, ?, ?)")))
        return failSql();
    for (QMap<QPair<int, int>, AttendanceStatus>::const_iterator it = attendance_.constBegin();
         it != attendance_.constEnd(); ++it) {
        query.addBindValue(it.key().first);
        query.addBindValue(it.key().second);
        query.addBindValue(toString(it.value()));
        if (!query.exec()) return failSql();
        query.finish();
    }
    if (!database.commit()) return failSql();
    return true;
}
const Student* Database::student(int id) const { return findById(students_, id); }
const Teacher* Database::teacher(int id) const { return findById(teachers_, id); }
const Subject* Database::subject(int id) const { return findById(subjects_, id); }
const Lesson* Database::lesson(int id) const { return findById(lessons_, id); }
QStringList Database::groups() const {
    QStringList result;
    for (const Student& student : students_) {
        if (!result.contains(student.group)) result.append(student.group);
    }
    result.sort();
    return result;
}
bool Database::addStudent(const QString& fullName, const QString& group) {
    const QString name = trimmed(fullName), number = trimmed(group);
    if (name.isEmpty() || number.isEmpty()) {
        return fail(QStringLiteral("Заполните ФИО и группу."));
    }
    students_.append(Student{{nextId(students_), name}, number});
    return persist();
}
bool Database::updateStudent(int id, const QString& fullName, const QString& group) {
    Student* student = findById(students_, id);
    if (student == nullptr) return fail(QStringLiteral("Студент не найден."));
    const QString name = trimmed(fullName), number = trimmed(group);
    if (name.isEmpty() || number.isEmpty()) {
        return fail(QStringLiteral("Заполните ФИО и группу."));
    }
    student->fullName = name;
    student->group = number;
    return persist();
}
bool Database::removeStudent(int id) {
    QVector<Student>::iterator it = std::find_if(students_.begin(), students_.end(),
                                                 [id](const Student& student) {
                                                     return student.id == id;
                                                 });
    if (it == students_.end()) return fail(QStringLiteral("Студент не найден."));
    students_.erase(it);
    for (QMap<QPair<int, int>, AttendanceStatus>::iterator record = attendance_.begin();
         record != attendance_.end();) {
        record = record.key().first == id ? attendance_.erase(record) : std::next(record);
    }
    return persist();
}
bool Database::addTeacher(const QString& fullName, const QString& department,
                          const QString& position) {
    const QString name = trimmed(fullName);
    if (name.isEmpty()) return fail(QStringLiteral("ФИО не может быть пустым."));
    teachers_.append(Teacher{{nextId(teachers_), name}, trimmed(department), trimmed(position)});
    return persist();
}
bool Database::updateTeacher(int id, const QString& fullName, const QString& department,
                             const QString& position) {
    Teacher* teacher = findById(teachers_, id);
    if (teacher == nullptr) return fail(QStringLiteral("Преподаватель не найден."));
    const QString name = trimmed(fullName);
    if (name.isEmpty()) return fail(QStringLiteral("ФИО не может быть пустым."));
    teacher->fullName = name;
    teacher->department = trimmed(department);
    teacher->position = trimmed(position);
    return persist();
}
bool Database::removeTeacher(int id) {
    const Teacher* teacher = findById(teachers_, id);
    if (teacher == nullptr) return fail(QStringLiteral("Преподаватель не найден."));
    const QString today = QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
    for (const Lesson& lesson : lessons_) {
        if (lesson.teacherId == id && lesson.date >= today) {
            return fail(QStringLiteral("Нельзя удалить преподавателя: у него запланированы "
                                       "занятия на текущую или будущую дату."));
        }
    }
    // Past lessons are kept, but they no longer have a teacher.
    for (Lesson& lesson : lessons_)
        if (lesson.teacherId == id) lesson.teacherId = 0;
    teachers_.erase(std::find_if(teachers_.begin(), teachers_.end(),
                                 [id](const Teacher& item) { return item.id == id; }));
    return persist();
}
bool Database::addSubject(const QString& name) {
    const QString title = trimmed(name);
    if (title.isEmpty()) return fail(QStringLiteral("Название предмета не может быть пустым."));
    for (const Subject& subject : subjects_) {
        if (subject.name.compare(title, Qt::CaseInsensitive) == 0) {
            return fail(QStringLiteral("Такой предмет уже существует."));
        }
    }
    subjects_.append(Subject{nextId(subjects_), title});
    return persist();
}
bool Database::updateSubject(int id, const QString& name) {
    Subject* subject = findById(subjects_, id);
    if (subject == nullptr) return fail(QStringLiteral("Предмет не найден."));
    const QString title = trimmed(name);
    if (title.isEmpty()) return fail(QStringLiteral("Название предмета не может быть пустым."));
    for (const Subject& other : subjects_) {
        if (other.id != id && other.name.compare(title, Qt::CaseInsensitive) == 0) {
            return fail(QStringLiteral("Такой предмет уже существует."));
        }
    }
    for (Lesson& lesson : lessons_) {
        if (lesson.discipline == subject->name) lesson.discipline = title;
    }
    subject->name = title;
    return persist();
}
bool Database::removeSubject(int id) {
    Subject* subject = findById(subjects_, id);
    if (subject == nullptr) return fail(QStringLiteral("Предмет не найден."));
    for (const Lesson& lesson : lessons_) {
        if (lesson.discipline == subject->name) {
            return fail(QStringLiteral("Нельзя удалить предмет, который используется в занятиях."));
        }
    }
    subjects_.erase(std::find_if(subjects_.begin(), subjects_.end(),
                                 [id](const Subject& item) { return item.id == id; }));
    return persist();
}
bool Database::addLesson(const QString& date, const QString& discipline, const QString& topic,
                         LessonType type, const QString& group, int teacherId) {
    const QString day = trimmed(date), subject = trimmed(discipline), number = trimmed(group);
    if (!QDate::fromString(day, QStringLiteral("yyyy-MM-dd")).isValid() ||
        subject.isEmpty() || number.isEmpty()) {
        return fail(QStringLiteral("Проверьте дату (ГГГГ-ММ-ДД), предмет и группу."));
    }
    if (teacher(teacherId) == nullptr) return fail(QStringLiteral("Преподаватель не найден."));
    Lesson lesson;
    lesson.id = nextId(lessons_);
    lesson.date = day;
    lesson.discipline = subject;
    lesson.topic = trimmed(topic);
    lesson.type = type;
    lesson.group = number;
    lesson.teacherId = teacherId;
    lessons_.append(lesson);
    return persist();
}
bool Database::updateLesson(int id, const QString& date, const QString& discipline,
                            const QString& topic, LessonType type, const QString& group,
                            int teacherId) {
    Lesson* lesson = findById(lessons_, id);
    if (lesson == nullptr) return fail(QStringLiteral("Занятие не найдено."));
    const QString day = trimmed(date), subject = trimmed(discipline), number = trimmed(group);
    if (!QDate::fromString(day, QStringLiteral("yyyy-MM-dd")).isValid() ||
        subject.isEmpty() || number.isEmpty()) {
        return fail(QStringLiteral("Проверьте дату (ГГГГ-ММ-ДД), предмет и группу."));
    }
    if (teacherId != 0 && teacher(teacherId) == nullptr)
        return fail(QStringLiteral("Преподаватель не найден."));
    lesson->date = day;
    lesson->discipline = subject;
    lesson->topic = trimmed(topic);
    lesson->type = type;
    lesson->group = number;
    lesson->teacherId = teacherId;
    return persist();
}
bool Database::removeLesson(int id) {
    QVector<Lesson>::iterator it = std::find_if(lessons_.begin(), lessons_.end(),
                                                [id](const Lesson& lesson) {
                                                    return lesson.id == id;
                                                });
    if (it == lessons_.end()) return fail(QStringLiteral("Занятие не найдено."));
    lessons_.erase(it);
    for (QMap<QPair<int, int>, AttendanceStatus>::iterator record = attendance_.begin();
         record != attendance_.end();) {
        record = record.key().second == id ? attendance_.erase(record) : std::next(record);
    }
    return persist();
}
bool Database::setAttendance(int studentId, int lessonId, AttendanceStatus status) {
    const Student* currentStudent = student(studentId);
    const Lesson* currentLesson = lesson(lessonId);
    if (currentStudent == nullptr || currentLesson == nullptr) {
        return fail(QStringLiteral("Студент или занятие не найдены."));
    }
    if (currentStudent->group != currentLesson->group) {
        return fail(QStringLiteral("Студент учится в другой группе."));
    }
    attendance_.insert({studentId, lessonId}, status);
    return persist();
}
bool Database::removeAttendance(int studentId, int lessonId) {
    attendance_.remove({studentId, lessonId});
    return persist();
}
bool Database::hasAttendance(int studentId, int lessonId) const {
    return attendance_.contains({studentId, lessonId});
}
AttendanceStatus Database::attendanceStatus(int studentId, int lessonId) const {
    return attendance_.value({studentId, lessonId}, AttendanceStatus::Present);
}
} // namespace attendance
