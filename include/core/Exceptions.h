#pragma once

#include <stdexcept>
#include <string>

namespace attendance {

/// @brief Базовый класс всех ошибок приложения.
///
/// Интерфейс ловит этот тип отдельно от std::exception и может показать
/// сообщение пользователю.
class AppException : public std::runtime_error {
public:
    /// @param message Текст для пользователя.
    explicit AppException(const std::string& message)
        : std::runtime_error(message) {}
};

/// @brief Неверный ввод или нарушено бизнес-правило.
class ValidationException : public AppException {
public:
    /// @param message Текст для пользователя.
    explicit ValidationException(const std::string& message)
        : AppException(message) {}
};

/// @brief Запрошенный объект не найден.
class NotFoundException : public AppException {
public:
    /// @param message Текст для пользователя.
    explicit NotFoundException(const std::string& message)
        : AppException(message) {}
};

/// @brief Объект или значение с таким ключом уже существует.
class DuplicateException : public AppException {
public:
    /// @param message Текст для пользователя.
    explicit DuplicateException(const std::string& message)
        : AppException(message) {}
};

/// @brief Не удалось прочитать или записать файл или базу данных.
class StorageException : public AppException {
public:
    /// @param message Текст для пользователя.
    explicit StorageException(const std::string& message)
        : AppException(message) {}
};

} // namespace attendance
