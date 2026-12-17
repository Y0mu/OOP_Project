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

/// @brief Главный менеджер данных (паттерн Singleton).
///
/// Хранит студентов, преподавателей, предметы, занятия и отметки в памяти,
/// проверяет связи между ними и передаёт сохранение в IDataStorage.
/// Объекты создаются через IEntityFactory.
class DatabaseManager {
public:
    /// @return Единственный экземпляр менеджера.
    static DatabaseManager& getInstance();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    DatabaseManager(DatabaseManager&&) = delete;
    DatabaseManager& operator=(DatabaseManager&&) = delete;

    /// @brief Заменяет фабрику, создающую объекты предметной области.
    /// @param factory Новая фабрика.
    /// @throws ValidationException Если фабрика равна nullptr.
    void setFactory(std::shared_ptr<IEntityFactory> factory);
    /// @brief Задаёт хранилище для load() и save().
    /// @param storage Новое хранилище.
    /// @throws ValidationException Если хранилище равно nullptr.
    void setStorage(std::unique_ptr<IDataStorage> storage);
    /// @return true, если хранилище задано.
    bool hasStorage() const noexcept;
    /// @return Текущее хранилище.
    /// @throws StorageException Если хранилище не задано.
    const IDataStorage& getStorage() const;

    /// @brief Добавляет студента со следующим свободным ID.
    /// @param fullName ФИО.
    /// @param groupNumber Номер группы.
    /// @return Созданный студент.
    /// @throws ValidationException Если какое-либо поле некорректно.
    /// @throws DuplicateException Если ID уже занят.
    std::shared_ptr<Student> addStudent(const std::string& fullName,
                                        const std::string& groupNumber);
    /// @brief Меняет ФИО и группу студента.
    ///
    /// Группу нельзя изменить, пока у студента есть отметки на занятиях
    /// старой группы.
    /// @throws NotFoundException Если студент не найден.
    /// @throws ValidationException Если данные некорректны или группа занята.
    void updateStudent(int id,
                       const std::string& fullName,
                       const std::string& groupNumber);
    /// @brief Удаляет студента вместе со всеми отметками.
    /// @throws NotFoundException Если студент не найден.
    void removeStudent(int id);
    /// @brief Ищет студента по ID.
    /// @throws NotFoundException Если студент не найден.
    std::shared_ptr<Student> findStudent(int id) const;
    /// @return true, если студент существует.
    bool hasStudent(int id) const noexcept;
    /// @return Все студенты по порядку ID.
    const std::map<int, std::shared_ptr<Student>>& getStudents() const noexcept;

    /// @brief Добавляет преподавателя со следующим свободным ID.
    /// @param fullName ФИО.
    /// @param department Название кафедры.
    /// @param position Должность.
    /// @return Созданный преподаватель.
    /// @throws ValidationException Если какое-либо поле некорректно.
    /// @throws DuplicateException Если ID уже занят.
    std::shared_ptr<Teacher> addTeacher(const std::string& fullName,
                                        const std::string& department,
                                        const std::string& position);
    /// @brief Меняет поля преподавателя.
    /// @throws NotFoundException Если преподаватель не найден.
    /// @throws ValidationException Если данные некорректны.
    void updateTeacher(int id,
                       const std::string& fullName,
                       const std::string& department,
                       const std::string& position);
    /// @brief Удаляет преподавателя, у которого нет занятий.
    /// @throws NotFoundException Если преподаватель не найден.
    /// @throws ValidationException Если у преподавателя есть занятия.
    void removeTeacher(int id);
    /// @brief Ищет преподавателя по ID.
    /// @throws NotFoundException Если преподаватель не найден.
    std::shared_ptr<Teacher> findTeacher(int id) const;
    /// @return true, если преподаватель существует.
    bool hasTeacher(int id) const noexcept;
    /// @return Все преподаватели по порядку ID.
    const std::map<int, std::shared_ptr<Teacher>>& getTeachers() const noexcept;

    /// @brief Добавляет предмет со следующим свободным ID.
    /// @param name Название предмета.
    /// @return Созданный предмет.
    /// @throws ValidationException Если название некорректно.
    /// @throws DuplicateException Если предмет с таким названием уже есть.
    std::shared_ptr<Subject> addSubject(const std::string& name);
    /// @brief Переименовывает предмет в списке и во всех занятиях.
    /// @throws NotFoundException Если предмет не найден.
    /// @throws ValidationException Если новое название некорректно.
    /// @throws DuplicateException Если у другого предмета уже есть такое название.
    void updateSubject(int id, const std::string& name);
    /// @brief Удаляет предмет, который не используется в занятиях.
    /// @throws NotFoundException Если предмет не найден.
    /// @throws ValidationException Если предмет используется в занятии.
    void removeSubject(int id);
    /// @brief Ищет предмет по ID.
    /// @throws NotFoundException Если предмет не найден.
    std::shared_ptr<Subject> findSubject(int id) const;
    /// @return true, если предмет существует.
    bool hasSubject(int id) const noexcept;
    /// @return Все предметы по порядку ID.
    const std::map<int, std::shared_ptr<Subject>>& getSubjects() const noexcept;

    /// @brief Добавляет занятие со следующим свободным ID.
    /// @param date Дата в формате YYYY-MM-DD.
    /// @param discipline Название предмета.
    /// @param topic Тема или пустая строка.
    /// @param type Тип занятия.
    /// @param groupNumber Номер группы.
    /// @param teacherId ID существующего преподавателя.
    /// @return Созданное занятие.
    /// @throws NotFoundException Если преподаватель не найден.
    /// @throws ValidationException Если какое-либо поле некорректно.
    /// @throws DuplicateException Если ID уже занят.
    std::shared_ptr<Lesson> addLesson(const std::string& date,
                                      const std::string& discipline,
                                      const std::string& topic,
                                      LessonType type,
                                      const std::string& groupNumber,
                                      int teacherId);
    /// @brief Меняет занятие.
    ///
    /// Группу нельзя изменить, пока на занятии есть отметки студентов
    /// старой группы.
    /// @throws NotFoundException Если занятие или преподаватель не найдены.
    /// @throws ValidationException Если данные некорректны или группа занята.
    void updateLesson(int id,
                      const std::string& date,
                      const std::string& discipline,
                      const std::string& topic,
                      LessonType type,
                      const std::string& groupNumber,
                      int teacherId);
    /// @brief Удаляет занятие вместе со всеми его отметками.
    /// @throws NotFoundException Если занятие не найдено.
    void removeLesson(int id);
    /// @brief Ищет занятие по ID.
    /// @throws NotFoundException Если занятие не найдено.
    std::shared_ptr<Lesson> findLesson(int id) const;
    /// @return true, если занятие существует.
    bool hasLesson(int id) const noexcept;
    /// @return Все занятия по порядку ID.
    const std::map<int, std::shared_ptr<Lesson>>& getLessons() const noexcept;

    /// @brief Ставит отметку студенту на занятии.
    ///
    /// Повторная отметка для той же пары меняет статус. Студент должен
    /// учиться в группе занятия.
    /// @throws NotFoundException Если студент или занятие не найдены.
    /// @throws ValidationException Если студент из другой группы.
    void markAttendance(int studentId, int lessonId, AttendanceStatus status);
    /// @brief Удаляет отметку.
    /// @throws NotFoundException Если отметка не найдена.
    void removeAttendance(int studentId, int lessonId);
    /// @return true, если отметка существует.
    bool hasAttendance(int studentId, int lessonId) const noexcept;
    /// @brief Возвращает статус отметки.
    /// @throws NotFoundException Если отметка не найдена.
    AttendanceStatus getAttendanceStatus(int studentId, int lessonId) const;
    /// @return Все отметки с ключом (studentId, lessonId).
    const std::map<std::pair<int, int>, AttendanceRecord>&
    getAttendanceRecords() const noexcept;

    /// @brief Строит отчёт с помощью заданной стратегии (паттерн Strategy).
    ///
    /// Менеджер не знает тип отчёта, он только вызывает generate().
    /// @param strategy Стратегия отчёта.
    /// @return Текст отчёта.
    std::string buildReport(const IReportStrategy& strategy) const;

    /// @brief Сохраняет все данные в текущее хранилище.
    /// @throws StorageException Если хранилище не задано или сохранение не удалось.
    void save() const;
    /// @brief Заменяет все данные данными из текущего хранилища.
    ///
    /// Если снимок повреждён, выбрасывается исключение, а текущие данные
    /// остаются без изменений.
    /// @throws StorageException Если хранилище не задано или данные повреждены.
    void load();
    /// @brief Очищает все данные в памяти и сбрасывает счётчики ID.
    void clear() noexcept;

    /// @return Количество студентов.
    std::size_t studentCount() const noexcept;
    /// @return Количество преподавателей.
    std::size_t teacherCount() const noexcept;
    /// @return Количество предметов.
    std::size_t subjectCount() const noexcept;
    /// @return Количество занятий.
    std::size_t lessonCount() const noexcept;
    /// @return Количество отметок посещаемости.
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
