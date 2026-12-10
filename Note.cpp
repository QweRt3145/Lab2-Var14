#include "Note.h"
#include "NoteException.h"
#include <iomanip>
#include <sstream>
#include <functional>
#include <new>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

int Note::nextId_ = 1;

// ---------- ввод строки в UTF-8 ----------
bool readLineUtf8(std::istream& in, std::string& line) {
#ifdef _WIN32
    if (&in == &std::cin) {
        HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode = 0;
        if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode)) {   // ввод идет из консоли
            std::wstring wline;
            wchar_t buf[256];
            DWORD n = 0;
            while (true) {
                if (!ReadConsoleW(h, buf, 256, &n, NULL) || n == 0) {
                    if (wline.empty()) return false;
                    break;
                }
                wline.append(buf, n);
                if (wline.back() == L'\n') break;
            }
            if (!wline.empty() && wline[0] == L'\x1A') return false;   // Ctrl+Z: конец ввода
            while (!wline.empty() && (wline.back() == L'\n' || wline.back() == L'\r'))
                wline.pop_back();
            line.clear();
            if (!wline.empty()) {
                int len = WideCharToMultiByte(CP_UTF8, 0, wline.c_str(), (int)wline.size(),
                                              NULL, 0, NULL, NULL);
                line.assign(len, '\0');
                WideCharToMultiByte(CP_UTF8, 0, wline.c_str(), (int)wline.size(),
                                    &line[0], len, NULL, NULL);
            }
            return true;
        }
    }
#endif
    return static_cast<bool>(std::getline(in, line));
}

// ---------- вспомогательные функции ----------
static std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static bool isLeap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int daysInMonth(int m, int y) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && isLeap(y)) ? 29 : d[m - 1];
}

static int* allocBirth() {
    try {
        return new int[3];
    } catch (const std::bad_alloc&) {
        throw NoteException(ErrorCode::MemoryError,
            "Не удалось выделить память под дату рождения.");
    }
}

// ---------- проверки ----------
void Note::validateText(const std::string& value, const std::string& fieldName) {
    std::string t = trim(value);
    if (t.empty())
        throw NoteException(ErrorCode::EmptyField,
            "Поле \"" + fieldName + "\" не может быть пустым.");
    for (size_t i = 0; i < t.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(t[i]);
        if (ch < 32 && ch != '\t')
            throw NoteException(ErrorCode::InvalidArgument,
                "Поле \"" + fieldName + "\" содержит недопустимые (управляющие) символы.");
    }
}

void Note::validatePhone(const std::string& phone) {
    int digits = 0;
    for (size_t i = 0; i < phone.size(); ++i) {
        char c = phone[i];
        if (c >= '0' && c <= '9') ++digits;
        else if (c != '+' && c != '-' && c != '(' && c != ')' && c != ' ')
            throw NoteException(ErrorCode::InvalidPhone,
                std::string("Недопустимый символ '") + c +
                "' в номере телефона (разрешены цифры, + - ( ) и пробел).");
    }
    if (digits < 3 || digits > 15)
        throw NoteException(ErrorCode::InvalidPhone,
            "Номер телефона должен содержать от 3 до 15 цифр.");
}

void Note::validateDate(int day, int month, int year) {
    if (year < 1900 || year > 2100)
        throw NoteException(ErrorCode::InvalidDate,
            "Год должен быть в диапазоне 1900-2100.");
    if (month < 1 || month > 12)
        throw NoteException(ErrorCode::InvalidDate,
            "Месяц должен быть в диапазоне 1-12.");
    if (day < 1 || day > daysInMonth(month, year))
        throw NoteException(ErrorCode::InvalidDate,
            "В этом месяце нет такого числа (допустимо 1-" +
            std::to_string(daysInMonth(month, year)) + ").");
}

// Разбор даты вида ДД.ММ.ГГГГ (разделители: . / - или пробел)
void Note::parseDate(const std::string& text, int& day, int& month, int& year) {
    std::string s = text;
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == '.' || s[i] == '/' || s[i] == '-') s[i] = ' ';
    std::istringstream iss(s);
    std::string rest;
    if (!(iss >> day >> month >> year) || (iss >> rest))
        throw NoteException(ErrorCode::InvalidDate,
            "Дата должна быть в формате ДД.ММ.ГГГГ.");
    validateDate(day, month, year);
}

// ---------- конструкторы / деструктор ----------
Note::Note() : id_(nextId_++), surname_(""), name_(""), phone_(""), birth_(allocBirth()) {
    birth_[0] = birth_[1] = birth_[2] = 0;
    std::cout << "[Note #" << id_ << "] Конструктор без параметров" << std::endl;
}

Note::Note(const std::string& surname, const std::string& name,
           const std::string& phone, int day, int month, int year)
    : id_(nextId_++), birth_(nullptr) {
    validateText(surname, "Фамилия");
    validateText(name, "Имя");
    validatePhone(phone);
    validateDate(day, month, year);
    surname_ = trim(surname);
    name_ = trim(name);
    phone_ = trim(phone);
    birth_ = allocBirth();
    birth_[0] = day; birth_[1] = month; birth_[2] = year;
    std::cout << "[Note #" << id_ << "] Конструктор с параметрами ("
              << surname_ << ")" << std::endl;
}

Note::Note(const Note& other)
    : id_(nextId_++), surname_(other.surname_), name_(other.name_),
      phone_(other.phone_), birth_(allocBirth()) {
    for (int i = 0; i < 3; ++i) birth_[i] = other.birth_[i];
    std::cout << "[Note #" << id_ << "] Конструктор копирования (копия объекта #"
              << other.id_ << ")" << std::endl;
}

Note::~Note() {
    std::cout << "[Note #" << id_ << "] Деструктор (" << surname_ << ")" << std::endl;
    delete[] birth_;
}

// ---------- операторы ----------
Note& Note::operator=(const Note& other) {
    if (this != &other) {
        int* tmp = allocBirth();          // сначала выделяем, потом освобождаем
        for (int i = 0; i < 3; ++i) tmp[i] = other.birth_[i];
        delete[] birth_;
        birth_ = tmp;
        surname_ = other.surname_;
        name_ = other.name_;
        phone_ = other.phone_;
    }
    std::cout << "[Note #" << id_ << "] Оператор присваивания (из объекта #"
              << other.id_ << ")" << std::endl;
    return *this;
}

bool Note::operator<(const Note& other) const {
    return phoneKey() < other.phoneKey();
}

// ---------- get / set ----------
int Note::getId() const { return id_; }
const std::string& Note::getSurname() const { return surname_; }
const std::string& Note::getName() const { return name_; }
const std::string& Note::getPhone() const { return phone_; }

int Note::getBirth(int index) const {
    if (index < 0 || index > 2)
        throw NoteException(ErrorCode::IndexOutOfRange,
            "Индекс даты рождения должен быть 0, 1 или 2.");
    return birth_[index];
}
int Note::getDay() const { return birth_[0]; }
int Note::getMonth() const { return birth_[1]; }
int Note::getYear() const { return birth_[2]; }

void Note::setSurname(const std::string& surname) {
    validateText(surname, "Фамилия");
    surname_ = trim(surname);
}

void Note::setName(const std::string& name) {
    validateText(name, "Имя");
    name_ = trim(name);
}

void Note::setPhone(const std::string& phone) {
    validatePhone(phone);
    phone_ = trim(phone);
}

void Note::setBirth(int day, int month, int year) {
    validateDate(day, month, year);
    birth_[0] = day; birth_[1] = month; birth_[2] = year;
}

int Note::phoneKey() const {
    int key = 0, count = 0;
    for (size_t i = 0; i < phone_.size() && count < 3; ++i) {
        if (phone_[i] >= '0' && phone_[i] <= '9') {
            key = key * 10 + (phone_[i] - '0');
            ++count;
        }
    }
    return key;
}

// ---------- потоки ----------
// Для cin выводятся приглашения и при ошибке ввод повторяется;
// для остальных потоков (файлы) ошибка приводит к исключению.
std::istream& operator>>(std::istream& in, Note& note) {
    bool interactive = (&in == &std::cin);

    // Запрашивает одно поле: читает строку, проверяет, повторяет при ошибке
    auto ask = [&](const std::string& prompt,
                   const std::function<void(const std::string&)>& check) {
        while (true) {
            if (interactive) std::cout << prompt;
            std::string line;
            if (!readLineUtf8(in, line))
                throw NoteException(ErrorCode::InputError, "Ошибка чтения из потока ввода.");
            try {
                check(line);
                return trim(line);
            } catch (const NoteException& e) {
                if (!interactive) throw;
                std::cout << "Ошибка: " << e.what() << " Повторите ввод." << std::endl;
            }
        }
    };

    std::string surname = ask("Фамилия: ",
        [](const std::string& s) { Note::validateText(s, "Фамилия"); });
    std::string name = ask("Имя: ",
        [](const std::string& s) { Note::validateText(s, "Имя"); });
    std::string phone = ask("Телефон: ",
        [](const std::string& s) { Note::validatePhone(s); });
    int d = 0, m = 0, y = 0;
    ask("Дата рождения (ДД.ММ.ГГГГ): ",
        [&](const std::string& s) { Note::parseDate(s, d, m, y); });

    note.setSurname(surname);
    note.setName(name);
    note.setPhone(phone);
    note.setBirth(d, m, y);
    return in;
}

std::ostream& operator<<(std::ostream& out, const Note& note) {
    out << note.surname_ << " " << note.name_
        << " | тел.: " << note.phone_
        << " | д.р.: "
        << std::setfill('0') << std::setw(2) << note.birth_[0] << "."
        << std::setw(2) << note.birth_[1] << "."
        << std::setw(4) << note.birth_[2] << std::setfill(' ');
    return out;
}
