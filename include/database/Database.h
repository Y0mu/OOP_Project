/**
 * \file Database.h
 * \brief Хранилище данных приложения: Singleton и SQLite.
 *
 * Класс Database хранит данные в памяти и сохраняет их в файл SQLite
 * после каждого изменения.
 */
#pragma once

#include "domain/Domain.h"

#include <QMap>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>

namespace attendance {

/**
 * \brief Хранилище данных приложения (Singleton) с сохранением в SQLite.
 *
 * Все изменения сразу записываются в файл базы данных.
 */
class Database {
public:
    static Database& instance();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    /// @brief Открывает файл SQLite, создаёт таблицы и загружает данные.
    bool open(const QString& path);

    const QVector<Student>& students() const noexcept { return students_; }
    const QVector<Teacher>& teachers() const noexcept { return teachers_; }
    const QVector<Subject>& subjects() const noexcept { return subjects_; }
    const QVector<Lesson>& lessons() const noexcept { return lessons_; }
    const QMap<QPair<int, int>, AttendanceStatus>& attendance() const noexcept {
        return attendance_;
    }

    const Student* student(int id) const;
    const Teacher* teacher(int id) const;
    const Subject* subject(int id) const;
    const Lesson* lesson(int id) const;
    QStringList groups() const;

    bool addStudent(const QString& fullName, const QString& group);
    bool updateStudent(int id, const QString& fullName, const QString& group);
    bool removeStudent(int id);
    bool addTeacher(const QString& fullName, const QString& department,
                    const QString& position);
    bool updateTeacher(int id, const QString& fullName, const QString& department,
                       const QString& position);
    bool removeTeacher(int id);
    bool addSubject(const QString& name);
    bool updateSubject(int id, const QString& name);
    bool removeSubject(int id);
    bool addLesson(const QString& date, const QString& discipline, const QString& topic,
                   LessonType type, const QString& group, int teacherId);
    bool updateLesson(int id, const QString& date, const QString& discipline,
                      const QString& topic, LessonType type, const QString& group,
                      int teacherId);
    bool removeLesson(int id);
    bool setAttendance(int studentId, int lessonId, AttendanceStatus status);
    bool removeAttendance(int studentId, int lessonId);
    bool hasAttendance(int studentId, int lessonId) const;
    AttendanceStatus attendanceStatus(int studentId, int lessonId) const;

    /// @return Текст последней ошибки.
    const QString& lastError() const noexcept { return error_; }

private:
    Database() = default;
    bool fail(const QString& message);
    bool persist();
    bool load();

    QVector<Student> students_;
    QVector<Teacher> teachers_;
    QVector<Subject> subjects_;
    QVector<Lesson> lessons_;
    QMap<QPair<int, int>, AttendanceStatus> attendance_;
    QString error_;
};

} // namespace attendance
