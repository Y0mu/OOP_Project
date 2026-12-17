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

/// @brief Main data manager (Singleton pattern).
///
/// Keeps students, teachers, subjects, lessons and marks in memory,
/// checks links between them and passes saving to IDataStorage.
/// Objects are created through IEntityFactory.
class DatabaseManager {
public:
    /// @return The only instance of the manager.
    static DatabaseManager& getInstance();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    DatabaseManager(DatabaseManager&&) = delete;
    DatabaseManager& operator=(DatabaseManager&&) = delete;

    /// @brief Replaces the factory that creates domain objects.
    /// @param factory New factory.
    /// @throws ValidationException When the factory is null.
    void setFactory(std::shared_ptr<IEntityFactory> factory);
    /// @brief Sets the storage for load() and save().
    /// @param storage New storage.
    /// @throws ValidationException When the storage is null.
    void setStorage(std::unique_ptr<IDataStorage> storage);
    /// @return True when a storage is set.
    bool hasStorage() const noexcept;
    /// @return Current storage.
    /// @throws StorageException When no storage is set.
    const IDataStorage& getStorage() const;

    /// @brief Adds a student with the next free ID.
    /// @param fullName Full name.
    /// @param groupNumber Group number.
    /// @return Created student.
    /// @throws ValidationException When a field is not valid.
    /// @throws DuplicateException When the ID is already taken.
    std::shared_ptr<Student> addStudent(const std::string& fullName,
                                        const std::string& groupNumber);
    /// @brief Changes a student's name and group.
    ///
    /// The group cannot be changed while the student has marks on lessons
    /// of the old group.
    /// @throws NotFoundException When the student does not exist.
    /// @throws ValidationException When the data is invalid or the group is locked.
    void updateStudent(int id,
                       const std::string& fullName,
                       const std::string& groupNumber);
    /// @brief Removes a student together with all marks.
    /// @throws NotFoundException When the student does not exist.
    void removeStudent(int id);
    /// @brief Finds a student by ID.
    /// @throws NotFoundException When the student does not exist.
    std::shared_ptr<Student> findStudent(int id) const;
    /// @return True when the student exists.
    bool hasStudent(int id) const noexcept;
    /// @return All students ordered by ID.
    const std::map<int, std::shared_ptr<Student>>& getStudents() const noexcept;

    /// @brief Adds a teacher with the next free ID.
    /// @param fullName Full name.
    /// @param department Department name.
    /// @param position Position name.
    /// @return Created teacher.
    /// @throws ValidationException When a field is not valid.
    /// @throws DuplicateException When the ID is already taken.
    std::shared_ptr<Teacher> addTeacher(const std::string& fullName,
                                        const std::string& department,
                                        const std::string& position);
    /// @brief Changes a teacher's fields.
    /// @throws NotFoundException When the teacher does not exist.
    /// @throws ValidationException When the data is invalid.
    void updateTeacher(int id,
                       const std::string& fullName,
                       const std::string& department,
                       const std::string& position);
    /// @brief Removes a teacher who has no lessons.
    /// @throws NotFoundException When the teacher does not exist.
    /// @throws ValidationException When the teacher has lessons.
    void removeTeacher(int id);
    /// @brief Finds a teacher by ID.
    /// @throws NotFoundException When the teacher does not exist.
    std::shared_ptr<Teacher> findTeacher(int id) const;
    /// @return True when the teacher exists.
    bool hasTeacher(int id) const noexcept;
    /// @return All teachers ordered by ID.
    const std::map<int, std::shared_ptr<Teacher>>& getTeachers() const noexcept;

    /// @brief Adds a subject with the next free ID.
    /// @param name Subject name.
    /// @return Created subject.
    /// @throws ValidationException When the name is not valid.
    /// @throws DuplicateException When a subject with this name already exists.
    std::shared_ptr<Subject> addSubject(const std::string& name);
    /// @brief Renames a subject in the list and in all lessons.
    /// @throws NotFoundException When the subject does not exist.
    /// @throws ValidationException When the new name is not valid.
    /// @throws DuplicateException When another subject has this name.
    void updateSubject(int id, const std::string& name);
    /// @brief Removes a subject that is not used in lessons.
    /// @throws NotFoundException When the subject does not exist.
    /// @throws ValidationException When the subject is used in a lesson.
    void removeSubject(int id);
    /// @brief Finds a subject by ID.
    /// @throws NotFoundException When the subject does not exist.
    std::shared_ptr<Subject> findSubject(int id) const;
    /// @return True when the subject exists.
    bool hasSubject(int id) const noexcept;
    /// @return All subjects ordered by ID.
    const std::map<int, std::shared_ptr<Subject>>& getSubjects() const noexcept;

    /// @brief Adds a lesson with the next free ID.
    /// @param date Date in YYYY-MM-DD format.
    /// @param discipline Subject name.
    /// @param topic Topic or empty string.
    /// @param type Lesson type.
    /// @param groupNumber Group number.
    /// @param teacherId Existing teacher ID.
    /// @return Created lesson.
    /// @throws NotFoundException When the teacher does not exist.
    /// @throws ValidationException When a field is not valid.
    /// @throws DuplicateException When the ID is already taken.
    std::shared_ptr<Lesson> addLesson(const std::string& date,
                                      const std::string& discipline,
                                      const std::string& topic,
                                      LessonType type,
                                      const std::string& groupNumber,
                                      int teacherId);
    /// @brief Changes a lesson.
    ///
    /// The group cannot be changed while the lesson has marks of students
    /// from the old group.
    /// @throws NotFoundException When the lesson or the teacher does not exist.
    /// @throws ValidationException When the data is invalid or the group is locked.
    void updateLesson(int id,
                      const std::string& date,
                      const std::string& discipline,
                      const std::string& topic,
                      LessonType type,
                      const std::string& groupNumber,
                      int teacherId);
    /// @brief Removes a lesson together with all its marks.
    /// @throws NotFoundException When the lesson does not exist.
    void removeLesson(int id);
    /// @brief Finds a lesson by ID.
    /// @throws NotFoundException When the lesson does not exist.
    std::shared_ptr<Lesson> findLesson(int id) const;
    /// @return True when the lesson exists.
    bool hasLesson(int id) const noexcept;
    /// @return All lessons ordered by ID.
    const std::map<int, std::shared_ptr<Lesson>>& getLessons() const noexcept;

    /// @brief Sets a mark for a student on a lesson.
    ///
    /// A second mark for the same pair updates the status. The student
    /// must be in the group of the lesson.
    /// @throws NotFoundException When the student or the lesson does not exist.
    /// @throws ValidationException When the student is from another group.
    void markAttendance(int studentId, int lessonId, AttendanceStatus status);
    /// @brief Removes a mark.
    /// @throws NotFoundException When the mark does not exist.
    void removeAttendance(int studentId, int lessonId);
    /// @return True when the mark exists.
    bool hasAttendance(int studentId, int lessonId) const noexcept;
    /// @brief Returns the mark status.
    /// @throws NotFoundException When the mark does not exist.
    AttendanceStatus getAttendanceStatus(int studentId, int lessonId) const;
    /// @return All marks with the key (studentId, lessonId).
    const std::map<std::pair<int, int>, AttendanceRecord>&
    getAttendanceRecords() const noexcept;

    /// @brief Builds a report using the given strategy (Strategy pattern).
    ///
    /// The manager does not know the report type, it only calls generate().
    /// @param strategy Report strategy.
    /// @return Report text.
    std::string buildReport(const IReportStrategy& strategy) const;

    /// @brief Saves all data to the current storage.
    /// @throws StorageException When no storage is set or saving fails.
    void save() const;
    /// @brief Replaces all data with the data from the current storage.
    ///
    /// If the snapshot is broken, an exception is thrown and the current
    /// data stays unchanged.
    /// @throws StorageException When no storage is set or the data is broken.
    void load();
    /// @brief Removes all data from memory and resets the ID counters.
    void clear() noexcept;

    /// @return Number of students.
    std::size_t studentCount() const noexcept;
    /// @return Number of teachers.
    std::size_t teacherCount() const noexcept;
    /// @return Number of subjects.
    std::size_t subjectCount() const noexcept;
    /// @return Number of lessons.
    std::size_t lessonCount() const noexcept;
    /// @return Number of attendance marks.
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
