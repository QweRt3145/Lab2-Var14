#pragma once
#include <iostream>
#include <string>

// Читает одну строку из потока в UTF-8. Для консоли Windows использует
// широкий ввод (ReadConsoleW): обычный getline в кодовой странице UTF-8
// на Windows 10 теряет русские буквы. Для остальных потоков -- std::getline.
bool readLineUtf8(std::istream& in, std::string& line);

// Запись телефонной книги: фамилия, имя, телефон, день рождения
class Note {
private:
    static int nextId_;      // счетчик для нумерации объектов в сообщениях
    int id_;                 // номер объекта (для вывода сообщений)
    std::string surname_;
    std::string name_;
    std::string phone_;
    int* birth_;             // динамический массив из 3 чисел: день, месяц, год

public:
    // Конструкторы и деструктор (каждый печатает сообщение)
    Note();
    Note(const std::string& surname, const std::string& name,
         const std::string& phone, int day, int month, int year);
    Note(const Note& other);
    ~Note();

    // Операторы
    Note& operator=(const Note& other);
    bool operator<(const Note& other) const;   // по 3 первым цифрам телефона

    // Методы доступа
    int getId() const;
    const std::string& getSurname() const;
    const std::string& getName() const;
    const std::string& getPhone() const;
    int getBirth(int index) const;             // 0 - день, 1 - месяц, 2 - год
    int getDay() const;
    int getMonth() const;
    int getYear() const;

    void setSurname(const std::string& surname);
    void setName(const std::string& name);
    void setPhone(const std::string& phone);
    void setBirth(int day, int month, int year);

    // Ключ сортировки: число из первых трех цифр номера телефона
    int phoneKey() const;

    // Проверки (бросают NoteException)
    static void validateText(const std::string& value, const std::string& fieldName);
    static void validatePhone(const std::string& phone);
    static void validateDate(int day, int month, int year);
    static void parseDate(const std::string& text, int& day, int& month, int& year);

    // Потоковый ввод/вывод
    friend std::istream& operator>>(std::istream& in, Note& note);
    friend std::ostream& operator<<(std::ostream& out, const Note& note);
};
