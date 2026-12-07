#include "NoteList.h"
#include "NoteException.h"
#include <new>

int NoteList::nextId_ = 1;

// ---------- сравнение строк без учета регистра (ASCII + кириллица UTF-8) ----------
static std::string toLowerUtf8(const std::string& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c >= 'A' && c <= 'Z') {
            r += static_cast<char>(c + 32);
        } else if (c == 0xD0 && i + 1 < s.size()) {
            unsigned char d = static_cast<unsigned char>(s[++i]);
            if (d >= 0x90 && d <= 0x9F) { r += static_cast<char>(0xD0); r += static_cast<char>(d + 0x20); }      // А-П
            else if (d >= 0xA0 && d <= 0xAF) { r += static_cast<char>(0xD1); r += static_cast<char>(d - 0x20); } // Р-Я
            else if (d == 0x81) { r += static_cast<char>(0xD1); r += static_cast<char>(0x91); }                 // Ё
            else { r += static_cast<char>(0xD0); r += static_cast<char>(d); }
        } else {
            r += static_cast<char>(c);
        }
    }
    return r;
}

// ---------- вспомогательные ----------
Note** NoteList::allocArray(int n) {
    try {
        return new Note*[n];
    } catch (const std::bad_alloc&) {
        throw NoteException(ErrorCode::MemoryError,
            "Не удалось выделить память под массив записей.");
    }
}

Note** NoteList::cloneItems(const NoteList& src) {
    Note** arr = allocArray(src.capacity_);
    int created = 0;
    try {
        for (; created < src.size_; ++created)
            arr[created] = new Note(*src.items_[created]);
    } catch (...) {                         // не оставляем утечек при сбое
        for (int i = 0; i < created; ++i) delete arr[i];
        delete[] arr;
        throw;
    }
    return arr;
}

void NoteList::grow() {
    int newCap = capacity_ * 2;
    Note** arr = allocArray(newCap);
    for (int i = 0; i < size_; ++i) arr[i] = items_[i];   // переносим только указатели
    delete[] items_;
    items_ = arr;
    capacity_ = newCap;
}

void NoteList::checkIndex(int index) const {
    if (size_ == 0)
        throw NoteException(ErrorCode::EmptyList, "Список записей пуст.");
    if (index < 0 || index >= size_)
        throw NoteException(ErrorCode::IndexOutOfRange,
            "Недопустимый номер записи: " + std::to_string(index + 1) +
            " (допустимо от 1 до " + std::to_string(size_) + ").");
}

// ---------- конструкторы / деструктор ----------
NoteList::NoteList() : id_(nextId_++), items_(nullptr), size_(0), capacity_(4) {
    items_ = allocArray(capacity_);
    std::cout << "[NoteList #" << id_ << "] Конструктор без параметров" << std::endl;
}

NoteList::NoteList(int capacity) : id_(nextId_++), items_(nullptr), size_(0), capacity_(capacity) {
    if (capacity <= 0)
        throw NoteException(ErrorCode::InvalidArgument,
            "Начальная вместимость списка должна быть больше нуля.");
    items_ = allocArray(capacity_);
    std::cout << "[NoteList #" << id_ << "] Конструктор с параметрами (вместимость "
              << capacity_ << ")" << std::endl;
}

NoteList::NoteList(const NoteList& other)
    : id_(nextId_++), items_(cloneItems(other)), size_(other.size_), capacity_(other.capacity_) {
    std::cout << "[NoteList #" << id_ << "] Конструктор копирования (копия списка #"
              << other.id_ << ")" << std::endl;
}

NoteList::~NoteList() {
    std::cout << "[NoteList #" << id_ << "] Деструктор (записей: " << size_ << ")" << std::endl;
    for (int i = 0; i < size_; ++i) delete items_[i];
    delete[] items_;
}

// ---------- операторы ----------
NoteList& NoteList::operator=(const NoteList& other) {
    if (this != &other) {
        Note** copy = cloneItems(other);     // если упадет, текущий список не пострадает
        for (int i = 0; i < size_; ++i) delete items_[i];
        delete[] items_;
        items_ = copy;
        size_ = other.size_;
        capacity_ = other.capacity_;
    }
    std::cout << "[NoteList #" << id_ << "] Оператор присваивания (из списка #"
              << other.id_ << ")" << std::endl;
    return *this;
}

Note& NoteList::operator[](int index) {
    checkIndex(index);
    return *items_[index];
}

const Note& NoteList::operator[](int index) const {
    checkIndex(index);
    return *items_[index];
}

// ---------- get ----------
int NoteList::getId() const { return id_; }
int NoteList::getSize() const { return size_; }
int NoteList::getCapacity() const { return capacity_; }
bool NoteList::isEmpty() const { return size_ == 0; }

// ---------- операции ----------
void NoteList::insert(int pos, const Note& note) {
    if (pos < 0 || pos > size_)
        throw NoteException(ErrorCode::IndexOutOfRange,
            "Недопустимая позиция вставки: " + std::to_string(pos + 1) +
            " (допустимо от 1 до " + std::to_string(size_ + 1) + ").");
    Note* copy = nullptr;
    try {
        copy = new Note(note);               // вызывается конструктор копирования
    } catch (const std::bad_alloc&) {
        throw NoteException(ErrorCode::MemoryError, "Не удалось выделить память под запись.");
    }
    if (size_ == capacity_) {
        try { grow(); } catch (...) { delete copy; throw; }
    }
    for (int i = size_; i > pos; --i) items_[i] = items_[i - 1];
    items_[pos] = copy;
    ++size_;
}

void NoteList::add(const Note& note) {
    insert(size_, note);
}

void NoteList::remove(int pos) {
    checkIndex(pos);
    delete items_[pos];                      // вызывается деструктор записи
    for (int i = pos; i < size_ - 1; ++i) items_[i] = items_[i + 1];
    --size_;
}

void NoteList::clear() {
    for (int i = 0; i < size_; ++i) delete items_[i];
    size_ = 0;
}

bool NoteList::isSorted() const {
    for (int i = 1; i < size_; ++i)
        if (*items_[i] < *items_[i - 1]) return false;
    return true;
}

// Сортировка вставками по указателям. Строгое "<" делает ее устойчивой:
// записи с одинаковым ключом сохраняют взаимный порядок.
void NoteList::sort() {
    for (int i = 1; i < size_; ++i) {
        Note* cur = items_[i];
        int j = i - 1;
        while (j >= 0 && *cur < *items_[j]) {
            items_[j + 1] = items_[j];
            --j;
        }
        items_[j + 1] = cur;
    }
}

int* NoteList::findBySurname(const std::string& surname, int& count) const {
    count = 0;
    std::string key = toLowerUtf8(surname);
    int* res = nullptr;
    try {
        res = new int[size_ > 0 ? size_ : 1];
    } catch (const std::bad_alloc&) {
        throw NoteException(ErrorCode::MemoryError, "Не удалось выделить память под результат поиска.");
    }
    for (int i = 0; i < size_; ++i)
        if (toLowerUtf8(items_[i]->getSurname()) == key) res[count++] = i;
    if (count == 0) { delete[] res; return nullptr; }
    return res;
}

// ---------- вывод ----------
std::ostream& operator<<(std::ostream& out, const NoteList& list) {
    if (list.size_ == 0) {
        out << "(список пуст)";
        return out;
    }
    for (int i = 0; i < list.size_; ++i) {
        out << (i + 1) << ". " << *list.items_[i];
        if (i + 1 < list.size_) out << "\n";
    }
    return out;
}
