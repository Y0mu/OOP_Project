#include "database/DatabaseManager.h"

#include "core/Exceptions.h"
#include "domain/Lesson.h"
#include "domain/Student.h"
#include "domain/Subject.h"
#include "domain/Teacher.h"
#include "factory/EducationalEntityFactory.h"
#include "factory/IEntityFactory.h"
#include "report/ReportStrategy.h"

#include <utility>

namespace attendance {

DatabaseManager& DatabaseManager::getInstance() {
    // Thread-safe local static (Meyers singleton).
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager()
    : factory_(std::make_shared<EducationalEntityFactory>()) {}

void DatabaseManager::setFactory(std::shared_ptr<IEntityFactory> factory) {
    if (!factory) {
        throw ValidationException("Фабрика объектов не задана.");
    }
    factory_ = std::move(factory);
}

void DatabaseManager::setStorage(std::unique_ptr<IDataStorage> storage) {
    if (!storage) {
        throw ValidationException("Хранилище данных не задано.");
    }
    storage_ = std::move(storage);
}

bool DatabaseManager::hasStorage() const noexcept {
    return storage_ != nullptr;
}

const IDataStorage& DatabaseManager::getStorage() const {
    ensureStorage();
    return *storage_;
}

// Students

std::shared_ptr<Student> DatabaseManager::addStudent(
    const std::string& fullName,
    const std::string& groupNumber) {
    const int id = nextStudentId_;
    const auto student = factory_->createStudent(id, fullName, groupNumber);

    if (!students_.emplace(id, student).second) {
        throw DuplicateException("Студент с ID=" + std::to_string(id) +
                                 " уже существует.");
    }

    nextStudentId_ = id + 1;
    return student;
}

void DatabaseManager::updateStudent(int id,
                                    const std::string& fullName,
                                    const std::string& groupNumber) {
    const auto student = findStudent(id);
    const Student validated(id, fullName, groupNumber);

    if (validated.getGroupNumber() != student->getGroupNumber()) {
        // Marks must match the new group.
        for (const auto& entry : attendance_) {
            if (entry.first.first != id) {
                continue;
            }
            const auto lesson = findLesson(entry.first.second);
            if (lesson->getGroupNumber() != validated.getGroupNumber()) {
                throw ValidationException(
                    "Нельзя изменить группу студента: у него есть отметки по "
                    "занятиям группы «" + lesson->getGroupNumber() +
                    "». Сначала удалите эти отметки.");
            }
        }
    }

    // Temp object validates data, then we update the real one:
    // outside shared_ptr still points to the same object.
    student->setFullName(validated.getFullName());
    student->setGroupNumber(validated.getGroupNumber());
}

void DatabaseManager::removeStudent(int id) {
    const auto iterator = students_.find(id);
    if (iterator == students_.end()) {
        throw NotFoundException("Студент с ID=" + std::to_string(id) +
                                " не найден.");
    }
    students_.erase(iterator);

    for (auto attendanceIt = attendance_.begin();
         attendanceIt != attendance_.end();) {
        if (attendanceIt->first.first == id) {
            attendanceIt = attendance_.erase(attendanceIt);
        } else {
            ++attendanceIt;
        }
    }
}

std::shared_ptr<Student> DatabaseManager::findStudent(int id) const {
    const auto iterator = students_.find(id);
    if (iterator == students_.end()) {
        throw NotFoundException("Студент с ID=" + std::to_string(id) +
                                " не найден.");
    }
    return iterator->second;
}

bool DatabaseManager::hasStudent(int id) const noexcept {
    return students_.find(id) != students_.end();
}

const std::map<int, std::shared_ptr<Student>>&
DatabaseManager::getStudents() const noexcept {
    return students_;
}

// Teachers

std::shared_ptr<Teacher> DatabaseManager::addTeacher(
    const std::string& fullName,
    const std::string& department,
    const std::string& position) {
    const int id = nextTeacherId_;
    const auto teacher =
        factory_->createTeacher(id, fullName, department, position);

    if (!teachers_.emplace(id, teacher).second) {
        throw DuplicateException("Преподаватель с ID=" + std::to_string(id) +
                                 " уже существует.");
    }

    nextTeacherId_ = id + 1;
    return teacher;
}

void DatabaseManager::updateTeacher(int id,
                                    const std::string& fullName,
                                    const std::string& department,
                                    const std::string& position) {
    const auto teacher = findTeacher(id);
    const Teacher validated(id, fullName, department, position);

    teacher->setFullName(validated.getFullName());
    teacher->setDepartment(validated.getDepartment());
    teacher->setPosition(validated.getPosition());
}

void DatabaseManager::removeTeacher(int id) {
    const auto iterator = teachers_.find(id);
    if (iterator == teachers_.end()) {
        throw NotFoundException("Преподаватель с ID=" + std::to_string(id) +
                                " не найден.");
    }

    for (const auto& entry : lessons_) {
        if (entry.second->getTeacherId() == id) {
            throw ValidationException(
                "Нельзя удалить преподавателя: он назначен на занятие ID=" +
                std::to_string(entry.first) + ".");
        }
    }

    teachers_.erase(iterator);
}

std::shared_ptr<Teacher> DatabaseManager::findTeacher(int id) const {
    const auto iterator = teachers_.find(id);
    if (iterator == teachers_.end()) {
        throw NotFoundException("Преподаватель с ID=" + std::to_string(id) +
                                " не найден.");
    }
    return iterator->second;
}

bool DatabaseManager::hasTeacher(int id) const noexcept {
    return teachers_.find(id) != teachers_.end();
}

const std::map<int, std::shared_ptr<Teacher>>&
DatabaseManager::getTeachers() const noexcept {
    return teachers_;
}

// Subjects

std::shared_ptr<Subject> DatabaseManager::addSubject(const std::string& name) {
    const int id = nextSubjectId_;
    const auto subject = factory_->createSubject(id, name);

    for (const auto& entry : subjects_) {
        if (entry.second->getName() == subject->getName()) {
            throw DuplicateException("Предмет «" + subject->getName() +
                                     "» уже есть в списке.");
        }
    }

    subjects_.emplace(id, subject);
    nextSubjectId_ = id + 1;
    return subject;
}

void DatabaseManager::updateSubject(int id, const std::string& name) {
    const auto subject = findSubject(id);
    const Subject validated(id, name);

    for (const auto& entry : subjects_) {
        if (entry.first != id &&
            entry.second->getName() == validated.getName()) {
            throw DuplicateException("Предмет «" + validated.getName() +
                                     "» уже есть в списке.");
        }
    }

    // Lessons keep the subject name, so rename it there too.
    const std::string oldName = subject->getName();
    if (oldName != validated.getName()) {
        for (const auto& entry : lessons_) {
            if (entry.second->getDiscipline() == oldName) {
                entry.second->setDiscipline(validated.getName());
            }
        }
    }

    subject->setName(validated.getName());
}

void DatabaseManager::removeSubject(int id) {
    const auto iterator = subjects_.find(id);
    if (iterator == subjects_.end()) {
        throw NotFoundException("Предмет с ID=" + std::to_string(id) +
                                " не найден.");
    }

    const std::string& name = iterator->second->getName();
    for (const auto& entry : lessons_) {
        if (entry.second->getDiscipline() == name) {
            throw ValidationException(
                "Нельзя удалить предмет: он используется в занятии ID=" +
                std::to_string(entry.first) + ".");
        }
    }

    subjects_.erase(iterator);
}

std::shared_ptr<Subject> DatabaseManager::findSubject(int id) const {
    const auto iterator = subjects_.find(id);
    if (iterator == subjects_.end()) {
        throw NotFoundException("Предмет с ID=" + std::to_string(id) +
                                " не найден.");
    }
    return iterator->second;
}

bool DatabaseManager::hasSubject(int id) const noexcept {
    return subjects_.find(id) != subjects_.end();
}

const std::map<int, std::shared_ptr<Subject>>&
DatabaseManager::getSubjects() const noexcept {
    return subjects_;
}

// Lessons

std::shared_ptr<Lesson> DatabaseManager::addLesson(
    const std::string& date,
    const std::string& discipline,
    const std::string& topic,
    LessonType type,
    const std::string& groupNumber,
    int teacherId) {
    if (!hasTeacher(teacherId)) {
        throw NotFoundException("Преподаватель с ID=" +
                                std::to_string(teacherId) + " не найден.");
    }

    const int id = nextLessonId_;
    const auto lesson = factory_->createLesson(
        id, date, discipline, topic, type, groupNumber, teacherId);

    if (!lessons_.emplace(id, lesson).second) {
        throw DuplicateException("Занятие с ID=" + std::to_string(id) +
                                 " уже существует.");
    }

    nextLessonId_ = id + 1;
    return lesson;
}

void DatabaseManager::updateLesson(int id,
                                   const std::string& date,
                                   const std::string& discipline,
                                   const std::string& topic,
                                   LessonType type,
                                   const std::string& groupNumber,
                                   int teacherId) {
    const auto lesson = findLesson(id);
    if (!hasTeacher(teacherId)) {
        throw NotFoundException("Преподаватель с ID=" +
                                std::to_string(teacherId) + " не найден.");
    }

    const Lesson validated(
        id, date, discipline, topic, type, groupNumber, teacherId);

    if (validated.getGroupNumber() != lesson->getGroupNumber()) {
        for (const auto& entry : attendance_) {
            if (entry.first.second != id) {
                continue;
            }
            const auto student = findStudent(entry.first.first);
            if (student->getGroupNumber() != validated.getGroupNumber()) {
                throw ValidationException(
                    "Нельзя изменить группу занятия: на нём уже отмечен "
                    "студент «" + student->getFullName() + "» из группы «" +
                    student->getGroupNumber() + "».");
            }
        }
    }

    lesson->setDate(validated.getDate());
    lesson->setDiscipline(validated.getDiscipline());
    lesson->setTopic(validated.getTopic());
    lesson->setType(validated.getType());
    lesson->setGroupNumber(validated.getGroupNumber());
    lesson->setTeacherId(validated.getTeacherId());
}

void DatabaseManager::removeLesson(int id) {
    const auto iterator = lessons_.find(id);
    if (iterator == lessons_.end()) {
        throw NotFoundException("Занятие с ID=" + std::to_string(id) +
                                " не найдено.");
    }
    lessons_.erase(iterator);

    for (auto attendanceIt = attendance_.begin();
         attendanceIt != attendance_.end();) {
        if (attendanceIt->first.second == id) {
            attendanceIt = attendance_.erase(attendanceIt);
        } else {
            ++attendanceIt;
        }
    }
}

std::shared_ptr<Lesson> DatabaseManager::findLesson(int id) const {
    const auto iterator = lessons_.find(id);
    if (iterator == lessons_.end()) {
        throw NotFoundException("Занятие с ID=" + std::to_string(id) +
                                " не найдено.");
    }
    return iterator->second;
}

bool DatabaseManager::hasLesson(int id) const noexcept {
    return lessons_.find(id) != lessons_.end();
}

const std::map<int, std::shared_ptr<Lesson>>&
DatabaseManager::getLessons() const noexcept {
    return lessons_;
}

// Attendance

void DatabaseManager::markAttendance(int studentId,
                                     int lessonId,
                                     AttendanceStatus status) {
    const auto student = findStudent(studentId);
    const auto lesson = findLesson(lessonId);

    if (student->getGroupNumber() != lesson->getGroupNumber()) {
        throw ValidationException(
            "Студент «" + student->getFullName() + "» учится в группе «" +
            student->getGroupNumber() + "», а занятие ID=" +
            std::to_string(lessonId) + " проводится для группы «" +
            lesson->getGroupNumber() + "».");
    }

    attendance_.insert_or_assign(
        std::make_pair(studentId, lessonId),
        AttendanceRecord(studentId, lessonId, status));
}

void DatabaseManager::removeAttendance(int studentId, int lessonId) {
    const auto iterator =
        attendance_.find(std::make_pair(studentId, lessonId));
    if (iterator == attendance_.end()) {
        throw NotFoundException(
            "Отметка студента ID=" + std::to_string(studentId) +
            " на занятии ID=" + std::to_string(lessonId) + " не найдена.");
    }
    attendance_.erase(iterator);
}

bool DatabaseManager::hasAttendance(int studentId, int lessonId) const noexcept {
    return attendance_.find(std::make_pair(studentId, lessonId)) !=
           attendance_.end();
}

AttendanceStatus DatabaseManager::getAttendanceStatus(int studentId,
                                                      int lessonId) const {
    const auto iterator =
        attendance_.find(std::make_pair(studentId, lessonId));
    if (iterator == attendance_.end()) {
        throw NotFoundException(
            "Отметка студента ID=" + std::to_string(studentId) +
            " на занятии ID=" + std::to_string(lessonId) + " отсутствует.");
    }
    return iterator->second.getStatus();
}

const std::map<std::pair<int, int>, AttendanceRecord>&
DatabaseManager::getAttendanceRecords() const noexcept {
    return attendance_;
}

// Reports

std::string DatabaseManager::buildReport(const IReportStrategy& strategy) const {
    return strategy.generate(*this);
}

// Save / load

void DatabaseManager::save() const {
    ensureStorage();

    DatabaseSnapshot snapshot;

    snapshot.students.reserve(students_.size());
    for (const auto& entry : students_) {
        const auto& student = entry.second;
        snapshot.students.push_back(StudentData{
            student->getId(), student->getFullName(), student->getGroupNumber()});
    }

    snapshot.teachers.reserve(teachers_.size());
    for (const auto& entry : teachers_) {
        const auto& teacher = entry.second;
        snapshot.teachers.push_back(TeacherData{teacher->getId(),
                                                teacher->getFullName(),
                                                teacher->getDepartment(),
                                                teacher->getPosition()});
    }

    snapshot.subjects.reserve(subjects_.size());
    for (const auto& entry : subjects_) {
        const auto& subject = entry.second;
        snapshot.subjects.push_back(
            SubjectData{subject->getId(), subject->getName()});
    }

    snapshot.lessons.reserve(lessons_.size());
    for (const auto& entry : lessons_) {
        const auto& lesson = entry.second;
        snapshot.lessons.push_back(LessonData{lesson->getId(),
                                              lesson->getDate(),
                                              lesson->getDiscipline(),
                                              lesson->getTopic(),
                                              lesson->getType(),
                                              lesson->getGroupNumber(),
                                              lesson->getTeacherId()});
    }

    snapshot.attendance.reserve(attendance_.size());
    for (const auto& entry : attendance_) {
        const auto& record = entry.second;
        snapshot.attendance.push_back(AttendanceData{
            record.getStudentId(), record.getLessonId(), record.getStatus()});
    }

    storage_->save(snapshot);
}

void DatabaseManager::load() {
    ensureStorage();

    const DatabaseSnapshot snapshot = storage_->load();

    std::map<int, std::shared_ptr<Student>> students;
    std::map<int, std::shared_ptr<Teacher>> teachers;
    std::map<int, std::shared_ptr<Subject>> subjects;
    std::map<int, std::shared_ptr<Lesson>> lessons;
    std::map<std::pair<int, int>, AttendanceRecord> attendance;

    try {
        for (const auto& data : snapshot.students) {
            if (students.find(data.id) != students.end()) {
                throw StorageException("Дублирующийся ID студента: " +
                                       std::to_string(data.id) + ".");
            }
            students.emplace(data.id,
                             factory_->createStudent(
                                 data.id, data.fullName, data.groupNumber));
        }

        for (const auto& data : snapshot.teachers) {
            if (teachers.find(data.id) != teachers.end()) {
                throw StorageException("Дублирующийся ID преподавателя: " +
                                       std::to_string(data.id) + ".");
            }
            teachers.emplace(
                data.id,
                factory_->createTeacher(
                    data.id, data.fullName, data.department, data.position));
        }

        for (const auto& data : snapshot.subjects) {
            if (subjects.find(data.id) != subjects.end()) {
                throw StorageException("Дублирующийся ID предмета: " +
                                       std::to_string(data.id) + ".");
            }
            subjects.emplace(
                data.id, factory_->createSubject(data.id, data.name));
        }

        for (const auto& data : snapshot.lessons) {
            if (lessons.find(data.id) != lessons.end()) {
                throw StorageException("Дублирующийся ID занятия: " +
                                       std::to_string(data.id) + ".");
            }
            if (teachers.find(data.teacherId) == teachers.end()) {
                throw StorageException(
                    "Занятие ID=" + std::to_string(data.id) +
                    " ссылается на несуществующего преподавателя ID=" +
                    std::to_string(data.teacherId) + ".");
            }
            lessons.emplace(
                data.id,
                factory_->createLesson(data.id,
                                       data.date,
                                       data.discipline,
                                       data.topic,
                                       data.type,
                                       data.groupNumber,
                                       data.teacherId));
        }

        for (const auto& data : snapshot.attendance) {
            const auto key = std::make_pair(data.studentId, data.lessonId);
            if (attendance.find(key) != attendance.end()) {
                throw StorageException(
                    "Дублирующаяся отметка для студента ID=" +
                    std::to_string(data.studentId) + " и занятия ID=" +
                    std::to_string(data.lessonId) + ".");
            }

            const auto studentIt = students.find(data.studentId);
            const auto lessonIt = lessons.find(data.lessonId);
            if (studentIt == students.end()) {
                throw StorageException(
                    "Отметка ссылается на несуществующего студента ID=" +
                    std::to_string(data.studentId) + ".");
            }
            if (lessonIt == lessons.end()) {
                throw StorageException(
                    "Отметка ссылается на несуществующее занятие ID=" +
                    std::to_string(data.lessonId) + ".");
            }
            if (studentIt->second->getGroupNumber() !=
                lessonIt->second->getGroupNumber()) {
                throw StorageException(
                    "Отметка студента ID=" + std::to_string(data.studentId) +
                    " относится к занятию другой группы.");
            }

            attendance.emplace(key,
                               AttendanceRecord(data.studentId,
                                                data.lessonId,
                                                data.status));
        }
    } catch (const ValidationException& error) {
        throw StorageException(std::string("Некорректные данные при загрузке: ") +
                               error.what());
    }

    // Replace data only after the whole snapshot is checked.
    students_ = std::move(students);
    teachers_ = std::move(teachers);
    subjects_ = std::move(subjects);
    lessons_ = std::move(lessons);
    attendance_ = std::move(attendance);
    recalculateNextIds();
}

void DatabaseManager::clear() noexcept {
    students_.clear();
    teachers_.clear();
    subjects_.clear();
    lessons_.clear();
    attendance_.clear();
    nextStudentId_ = 1;
    nextTeacherId_ = 1;
    nextSubjectId_ = 1;
    nextLessonId_ = 1;
}

std::size_t DatabaseManager::studentCount() const noexcept {
    return students_.size();
}

std::size_t DatabaseManager::teacherCount() const noexcept {
    return teachers_.size();
}

std::size_t DatabaseManager::subjectCount() const noexcept {
    return subjects_.size();
}

std::size_t DatabaseManager::lessonCount() const noexcept {
    return lessons_.size();
}

std::size_t DatabaseManager::attendanceCount() const noexcept {
    return attendance_.size();
}

void DatabaseManager::ensureStorage() const {
    if (!storage_) {
        throw StorageException("Хранилище данных не настроено.");
    }
}

void DatabaseManager::recalculateNextIds() noexcept {
    nextStudentId_ =
        students_.empty() ? 1 : students_.rbegin()->first + 1;
    nextTeacherId_ =
        teachers_.empty() ? 1 : teachers_.rbegin()->first + 1;
    nextSubjectId_ =
        subjects_.empty() ? 1 : subjects_.rbegin()->first + 1;
    nextLessonId_ =
        lessons_.empty() ? 1 : lessons_.rbegin()->first + 1;
}

} // namespace attendance
