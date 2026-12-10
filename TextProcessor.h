#pragma once
#include <iostream>
#include <string>

// Часть 2 задания: чтение текста из файла (файловый поток) и замена цифр
// словами с выводом каждого предложения с новой строки (строковые потоки).
// Загруженный текст хранится в динамической памяти (char*).
class TextProcessor {
private:
    static int nextId_;
    int id_;
    std::string fileName_;
    char* text_;          // динамическая копия текста файла (всегда заканчивается '\0')
    size_t length_;       // длина текста в байтах

    void setText(const std::string& content);   // выделяет память и копирует текст
    static const char* digitWord(char digit);   // '0' -> "ноль", ..., '9' -> "девять"

public:
    // Конструкторы и деструктор (каждый печатает сообщение)
    TextProcessor();
    explicit TextProcessor(const std::string& fileName);
    TextProcessor(const TextProcessor& other);
    ~TextProcessor();

    // Оператор присваивания
    TextProcessor& operator=(const TextProcessor& other);

    // Методы доступа
    int getId() const;
    const std::string& getFileName() const;
    const char* getText() const;
    size_t getLength() const;
    bool isLoaded() const;
    void setFileName(const std::string& fileName);   // сбрасывает загруженный текст

    // Читает файл fileName_ в text_ (бросает NoteException при ошибках)
    void loadFromFile();

    // Возвращает текст с цифрами, заменёнными словами; каждое предложение
    // на новой строке
    std::string replaceDigits() const;

    friend std::ostream& operator<<(std::ostream& out, const TextProcessor& tp);
};
