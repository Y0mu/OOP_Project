#pragma once

#include "domain/AttendanceRecord.h"
#include "domain/Enums.h"
#include "storage/IDataStorage.h"

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>

namespace attendance {

class Student;
class Teacher;
class Lesson;
class Subject;
class IEntityFactory;
class IReportStrategy;

// Main data manager (Singleton).
// Keeps students, teachers, lessons and marks,
// checks links and passes saving to storage.
class DatabaseManager {
public:
    static DatabaseManager& getInstance();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    DatabaseManager(DatabaseManager&&) = delete;
    DatabaseManager& operator=(DatabaseManager&&) = delete;

    // Set factory and storage.
    void setFactory(std::shared_ptr<IEntityFactory> factory);
    void setStorage(std::unique_ptr<IDataStorage> storage);
    bool hasStorage() const noexcept;
    const IDataStorage& getStorage() const;

    // Students
    std::shared_ptr<Student> addStudent(const std::string& fullName,
                                        const std::string& groupNumber);
    void updateStudent(int id,
                       const std::string& fullName,
                       const std::string& groupNumber);
    void removeStudent(int id);
    std::shared_ptr<Student> findStudent(int id) const;
    bool hasStudent(int id) const noexcept;
    const std::map<int, std::shared_ptr<Student>>& getStudents() const noexcept;

    // Teachers
    std::shared_ptr<Teacher> addTeacher(const std::string& fullName,
                                        const std::string& department,
                                        const std::string& position);
    void updateTeacher(int id,
                       const std::string& fullName,
                       const std::string& department,
                       const std::string& position);
    void removeTeacher(int id);
    std::shared_ptr<Teacher> findTeacher(int id) const;
    bool hasTeacher(int id) const noexcept;
    const std::map<int, std::shared_ptr<Teacher>>& getTeachers() const noexcept;

    // Subjects
    std::shared_ptr<Subject> addSubject(const std::string& name);
    void updateSubject(int id, const std::string& name);
    void removeSubject(int id);
    std::shared_ptr<Subject> findSubject(int id) const;
    bool hasSubject(int id) const noexcept;
    const std::map<int, std::shared_ptr<Subject>>& getSubjects() const noexcept;

    // Lessons
    std::shared_ptr<Lesson> addLesson(const std::string& date,
                                      const std::string& discipline,
                                      const std::string& topic,
                                      LessonType type,
                                      const std::string& groupNumber,
                                      int teacherId);
    void updateLesson(int id,
                      const std::string& date,
                      const std::string& discipline,
                      const std::string& topic,
                      LessonType type,
                      const std::string& groupNumber,
                      int teacherId);
    void removeLesson(int id);
    std::shared_ptr<Lesson> findLesson(int id) const;
    bool hasLesson(int id) const noexcept;
    const std::map<int, std::shared_ptr<Lesson>>& getLessons() const noexcept;

    // Attendance
    // A second mark for the same lesson updates the status.
    void markAttendance(int studentId, int lessonId, AttendanceStatus status);
    void removeAttendance(int studentId, int lessonId);
    bool hasAttendance(int studentId, int lessonId) const noexcept;
    AttendanceStatus getAttendanceStatus(int studentId, int lessonId) const;
    const std::map<std::pair<int, int>, AttendanceRecord>&
    getAttendanceRecords() const noexcept;

    // Reports
    // Strategy: the manager does not know the report type.
    std::string buildReport(const IReportStrategy& strategy) const;

    // Save and load
    void save() const;
    void load();
    void clear() noexcept;

    std::size_t studentCount() const noexcept;
    std::size_t teacherCount() const noexcept;
    std::size_t subjectCount() const noexcept;
    std::size_t lessonCount() const noexcept;
    std::size_t attendanceCount() const noexcept;

private:
    DatabaseManager();

    void ensureStorage() const;
    void recalculateNextIds() noexcept;

    std::map<int, std::shared_ptr<Student>> students_;
    std::map<int, std::shared_ptr<Teacher>> teachers_;
    std::map<int, std::shared_ptr<Subject>> subjects_;
    std::map<int, std::shared_ptr<Lesson>> lessons_;
    std::map<std::pair<int, int>, AttendanceRecord> attendance_;

    std::shared_ptr<IEntityFactory> factory_;
    std::unique_ptr<IDataStorage> storage_;

    int nextStudentId_ = 1;
    int nextTeacherId_ = 1;
    int nextSubjectId_ = 1;
    int nextLessonId_ = 1;
};

} // namespace attendance
