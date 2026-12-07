#pragma once
#include <iostream>
#include <string>
#include "Note.h"

// Динамический список записей (композиция: список владеет объектами Note).
// Хранится массив указателей Note**, поэтому вставка, удаление и сортировка
// только переставляют указатели и не копируют сами записи.
// Все индексы в интерфейсе класса 0-based; в сообщениях об ошибках
// номера показываются пользователю с единицы.
class NoteList {
private:
    static int nextId_;
    int id_;
    Note** items_;     // динамический массив указателей на записи
    int size_;         // сколько записей хранится
    int capacity_;     // сколько указателей помещается без перевыделения

    static Note** allocArray(int n);                 // new Note*[n] с проверкой
    static Note** cloneItems(const NoteList& src);   // глубокая копия записей
    void grow();                                     // увеличить вместимость вдвое
    void checkIndex(int index) const;                // 0 <= index < size_

public:
    // Конструкторы и деструктор (каждый печатает сообщение)
    NoteList();
    explicit NoteList(int capacity);
    NoteList(const NoteList& other);
    ~NoteList();

    // Операторы
    NoteList& operator=(const NoteList& other);
    Note& operator[](int index);
    const Note& operator[](int index) const;

    // Методы доступа
    int getId() const;
    int getSize() const;
    int getCapacity() const;
    bool isEmpty() const;

    // Операции над списком
    void insert(int pos, const Note& note);   // вставка в позицию 0..size
    void add(const Note& note);               // вставка в конец
    void remove(int pos);                     // удаление записи
    void clear();                             // удалить все записи

    // Сортировка по первым трем цифрам телефона (устойчивая)
    void sort();
    bool isSorted() const;

    // Поиск по фамилии без учета регистра. Возвращает new int[] с индексами
    // найденных записей (освобождает вызывающий через delete[]) или nullptr.
    int* findBySurname(const std::string& surname, int& count) const;

    friend std::ostream& operator<<(std::ostream& out, const NoteList& list);
};
