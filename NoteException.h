#pragma once
#include <exception>
#include <string>

// Коды исключительных ситуаций программы
enum class ErrorCode {
    EmptyField,       // пустое текстовое поле
    InvalidPhone,     // некорректный номер телефона
    InvalidDate,      // некорректная дата рождения
    IndexOutOfRange,  // позиция вне допустимого диапазона
    EmptyList,        // операция над пустым списком
    InputError,       // ошибка потока ввода
    FileError,        // ошибка работы с файлом
    MemoryError,      // не удалось выделить память
    InvalidArgument   // недопустимый аргумент (например, размер <= 0)
};

// Класс исключения с пояснительным текстом
class NoteException : public std::exception {
private:
    ErrorCode code_;
    std::string message_;
public:
    NoteException(ErrorCode code, const std::string& message);
    virtual ~NoteException() noexcept;
    const char* what() const noexcept override;
    ErrorCode getCode() const;
};
