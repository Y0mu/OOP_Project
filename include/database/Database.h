#pragma once

#include "domain/Domain.h"

#include <QMap>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>

namespace attendance {

// Хранилище всех данных приложения. Объект всегда один (Singleton):
// данные держим в памяти, а после каждого изменения сохраняем в SQLite.
class Database {
public:
    // Получить единственный экземпляр.
    static Database& instance();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Открыть файл SQLite, создать таблицы и загрузить данные в память.
    bool open(const QString& path);

    // Доступ только на чтение: снаружи нельзя незаметно поменять данные.
    const QVector<Student>& students() const noexcept { return students_; }
    const QVector<Teacher>& teachers() const noexcept { return teachers_; }
    const QVector<Subject>& subjects() const noexcept { return subjects_; }
    const QVector<Lesson>& lessons() const noexcept { return lessons_; }
    const QMap<QPair<int, int>, AttendanceStatus>& attendance() const noexcept {
        return attendance_;
    }

    // Поиск одного объекта по id. Если не нашли — nullptr.
    const Student* student(int id) const;
    const Teacher* teacher(int id) const;
    const Subject* subject(int id) const;
    const Lesson* lesson(int id) const;

    // Список всех групп, которые встречаются у студентов.
    QStringList groups() const;

    // Добавление, изменение и удаление студентов.
    bool addStudent(const QString& fullName, const QString& group);
    bool updateStudent(int id, const QString& fullName, const QString& group);
    bool removeStudent(int id);

    // Добавление, изменение и удаление преподавателей.
    bool addTeacher(const QString& fullName, const QString& department,
                    const QString& position);
    bool updateTeacher(int id, const QString& fullName, const QString& department,
                       const QString& position);
    bool removeTeacher(int id);

    // Добавление, изменение и удаление предметов.
    bool addSubject(const QString& name);
    bool updateSubject(int id, const QString& name);
    bool removeSubject(int id);

    // Добавление, изменение и удаление занятий.
    bool addLesson(const QString& date, const QString& discipline, const QString& topic,
                   LessonType type, const QString& group, int teacherId);
    bool updateLesson(int id, const QString& date, const QString& discipline,
                      const QString& topic, LessonType type, const QString& group,
                      int teacherId);
    bool removeLesson(int id);

    // Работа с отметками посещаемости: ключ — пара (студент, занятие).
    bool setAttendance(int studentId, int lessonId, AttendanceStatus status);
    bool removeAttendance(int studentId, int lessonId);
    bool hasAttendance(int studentId, int lessonId) const;
    AttendanceStatus attendanceStatus(int studentId, int lessonId) const;

    // Текст последней ошибки. Методы выше возвращают false, а причину кладут сюда.
    const QString& lastError() const noexcept { return error_; }

private:
    Database() = default;

    // Запомнить ошибку и вернуть false.
    bool fail(const QString& message);
    // Записать всё текущее состояние из памяти в файл базы.
    bool persist();
    // Прочитать данные из файла базы в память.
    bool load();

    QVector<Student> students_;
    QVector<Teacher> teachers_;
    QVector<Subject> subjects_;
    QVector<Lesson> lessons_;
    QMap<QPair<int, int>, AttendanceStatus> attendance_;
    QString error_;
};

} // namespace attendance