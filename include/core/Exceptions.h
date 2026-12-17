#pragma once

#include <stdexcept>
#include <string>

namespace attendance {

/// @brief Base class for all application errors.
///
/// The UI catches this type separately from std::exception and can show
/// its message to the user.
class AppException : public std::runtime_error {
public:
    /// @param message Text for the user.
    explicit AppException(const std::string& message)
        : std::runtime_error(message) {}
};

/// @brief Bad input or a broken business rule.
class ValidationException : public AppException {
public:
    /// @param message Text for the user.
    explicit ValidationException(const std::string& message)
        : AppException(message) {}
};

/// @brief The requested object was not found.
class NotFoundException : public AppException {
public:
    /// @param message Text for the user.
    explicit NotFoundException(const std::string& message)
        : AppException(message) {}
};

/// @brief An object or a value with the same key already exists.
class DuplicateException : public AppException {
public:
    /// @param message Text for the user.
    explicit DuplicateException(const std::string& message)
        : AppException(message) {}
};

/// @brief A file or a database could not be read or written.
class StorageException : public AppException {
public:
    /// @param message Text for the user.
    explicit StorageException(const std::string& message)
        : AppException(message) {}
};

} // namespace attendance
