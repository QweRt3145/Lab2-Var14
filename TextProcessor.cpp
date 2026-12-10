#include "TextProcessor.h"
#include "NoteException.h"
#include "Note.h"
#include <fstream>
#include <sstream>
#include <cstring>
#include <cctype>
#include <new>

int TextProcessor::nextId_ = 1;

// ---------- вспомогательные ----------
const char* TextProcessor::digitWord(char digit) {
    static const char* words[10] = {"ноль", "один", "два", "три", "четыре",
                                    "пять", "шесть", "семь", "восемь", "девять"};
    return words[digit - '0'];
}

// Буква (ASCII) или байт UTF-8 (>= 0x80, т.е. кириллица): рядом с ней
// слово-цифру надо отделить пробелом
static bool isLetterLike(char c) {
    unsigned char u = static_cast<unsigned char>(c);
    return u >= 0x80 || std::isalnum(u);
}

static bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

void TextProcessor::setText(const std::string& content) {
    char* buf = nullptr;
    try {
        buf = new char[content.size() + 1];
    } catch (const std::bad_alloc&) {
        throw NoteException(ErrorCode::MemoryError, "Не удалось выделить память под текст.");
    }
    std::memcpy(buf, content.c_str(), content.size() + 1);
    delete[] text_;                 // старый текст освобождаем только после успешного выделения
    text_ = buf;
    length_ = content.size();
}

// ---------- конструкторы / деструктор ----------
TextProcessor::TextProcessor()
    : id_(nextId_++), fileName_(""), text_(nullptr), length_(0) {
    std::cout << "[TextProcessor #" << id_ << "] Конструктор без параметров" << std::endl;
}

TextProcessor::TextProcessor(const std::string& fileName)
    : id_(nextId_++), fileName_(""), text_(nullptr), length_(0) {
    Note::validateText(fileName, "Имя файла");
    fileName_ = fileName;
    std::cout << "[TextProcessor #" << id_ << "] Конструктор с параметрами (файл \""
              << fileName_ << "\")" << std::endl;
}

TextProcessor::TextProcessor(const TextProcessor& other)
    : id_(nextId_++), fileName_(other.fileName_), text_(nullptr), length_(0) {
    if (other.text_ != nullptr) setText(other.text_);
    std::cout << "[TextProcessor #" << id_ << "] Конструктор копирования (копия объекта #"
              << other.id_ << ")" << std::endl;
}

TextProcessor::~TextProcessor() {
    std::cout << "[TextProcessor #" << id_ << "] Деструктор (файл \""
              << fileName_ << "\")" << std::endl;
    delete[] text_;
}

// ---------- оператор присваивания ----------
TextProcessor& TextProcessor::operator=(const TextProcessor& other) {
    if (this != &other) {
        if (other.text_ != nullptr) {
            setText(other.text_);
        } else {
            delete[] text_;
            text_ = nullptr;
            length_ = 0;
        }
        fileName_ = other.fileName_;
    }
    std::cout << "[TextProcessor #" << id_ << "] Оператор присваивания (из объекта #"
              << other.id_ << ")" << std::endl;
    return *this;
}

// ---------- get / set ----------
int TextProcessor::getId() const { return id_; }
const std::string& TextProcessor::getFileName() const { return fileName_; }
const char* TextProcessor::getText() const { return text_ ? text_ : ""; }
size_t TextProcessor::getLength() const { return length_; }
bool TextProcessor::isLoaded() const { return text_ != nullptr; }

void TextProcessor::setFileName(const std::string& fileName) {
    Note::validateText(fileName, "Имя файла");
    fileName_ = fileName;
    delete[] text_;
    text_ = nullptr;
    length_ = 0;
}

// ---------- чтение файла (файловый поток) ----------
void TextProcessor::loadFromFile() {
    if (fileName_.empty())
        throw NoteException(ErrorCode::FileError, "Не задано имя файла.");

    std::ifstream file(fileName_.c_str(), std::ios::binary);
    if (!file.is_open())
        throw NoteException(ErrorCode::FileError,
            "Не удалось открыть файл \"" + fileName_ + "\" (проверьте имя и путь).");

    std::ostringstream buffer;          // строковый поток-накопитель
    buffer << file.rdbuf();
    std::string content = buffer.str();

    // убираем BOM, который добавляет Блокнот при сохранении в UTF-8
    if (content.size() >= 3 && content.compare(0, 3, "\xEF\xBB\xBF") == 0)
        content.erase(0, 3);

    if (content.find_first_not_of(" \t\r\n") == std::string::npos)
        throw NoteException(ErrorCode::FileError,
            "Файл \"" + fileName_ + "\" пуст или содержит только пробелы.");

    setText(content);
}

// ---------- замена цифр словами (строковые потоки) ----------
// Предложение заканчивается на . ! ? (а также на их последовательности и
// закрывающие кавычки/скобки после них). Точка внутри числа (3.14)
// предложение не заканчивает. Пробельные символы схлопываются в один пробел,
// переводы строк внутри предложения превращаются в пробелы.
std::string TextProcessor::replaceDigits() const {
    if (text_ == nullptr)
        throw NoteException(ErrorCode::FileError, "Текст не загружен: сначала прочитайте файл.");

    std::istringstream in(text_);       // читаем текст посимвольно из строкового потока
    std::ostringstream result;          // накопленный результат
    std::ostringstream sentence;        // текущее предложение

    char lastOut = 0;                   // последний выведенный символ (0 - предложение пусто)
    bool pendingSpace = false;          // перед следующим символом нужен пробел
    bool lastWasDigitWord = false;
    bool prevOrigDigit = false;         // предыдущий исходный символ был цифрой

    auto flush = [&]() {
        std::string s = sentence.str();
        if (!s.empty()) result << s << '\n';
        sentence.str("");
        sentence.clear();
        lastOut = 0;
        pendingSpace = false;
        lastWasDigitWord = false;
    };

    char c;
    while (in.get(c)) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (lastOut != 0) pendingSpace = true;     // ведущие пробелы пропускаем
            prevOrigDigit = false;
            continue;
        }

        if (isDigitChar(c)) {
            if (pendingSpace || (lastOut != 0 && isLetterLike(lastOut))) sentence << ' ';
            sentence << digitWord(c);
            lastOut = 'x';              // "слово": следующий символ отделится пробелом
            pendingSpace = false;
            lastWasDigitWord = true;
            prevOrigDigit = true;
            continue;
        }

        if (pendingSpace) sentence << ' ';
        else if (lastWasDigitWord && isLetterLike(c)) sentence << ' ';
        pendingSpace = false;
        lastWasDigitWord = false;

        bool terminator = (c == '.' || c == '!' || c == '?');
        if (c == '.' && prevOrigDigit && isDigitChar(static_cast<char>(in.peek())))
            terminator = false;         // десятичная точка в числе

        sentence << c;
        lastOut = c;
        prevOrigDigit = false;

        if (terminator) {
            // присоединяем хвост: ?!, ..., закрывающие кавычки и скобки
            while (true) {
                int p = in.peek();
                if (p == '.' || p == '!' || p == '?' || p == '"' || p == ')') {
                    in.get(c);
                    sentence << c;
                } else {
                    break;
                }
            }
            flush();
        }
    }
    flush();                            // последнее предложение без знака в конце
    return result.str();
}

// ---------- вывод ----------
std::ostream& operator<<(std::ostream& out, const TextProcessor& tp) {
    out << "Файл: \"" << tp.fileName_ << "\", ";
    if (tp.text_) out << "загружено " << tp.length_ << " байт";
    else out << "текст не загружен";
    return out;
}
