#pragma once

#include <stdexcept>
#include <string>

namespace attendance {

// Base app exception.
// main() can catch it separately from std errors.
class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message)
        : std::runtime_error(message) {}
};

// Bad input or a broken business rule.
class ValidationException : public AppException {
public:
    explicit ValidationException(const std::string& message)
        : AppException(message) {}
};

// Object not found.
class NotFoundException : public AppException {
public:
    explicit NotFoundException(const std::string& message)
        : AppException(message) {}
};

// Duplicate ID.
class DuplicateException : public AppException {
public:
    explicit DuplicateException(const std::string& message)
        : AppException(message) {}
};

// File read/write error.
class StorageException : public AppException {
public:
    explicit StorageException(const std::string& message)
        : AppException(message) {}
};

} // namespace attendance
