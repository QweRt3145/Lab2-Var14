// Лабораторная работа №2, вариант 14.
// Часть 1: телефонная книга (класс Note, список NoteList).
// Часть 2: замена цифр словами в тексте из файла (класс TextProcessor).
#include <iostream>
#include <sstream>
#include <string>
#include <functional>
#include <new>

#include "Note.h"
#include "NoteList.h"
#include "NoteException.h"
#include "TextProcessor.h"

#ifdef _WIN32
#include <windows.h>
#endif

// ---------- ввод с клавиатуры ----------
// Весь ввод идет через getline, чтобы в буфере не оставались лишние переводы строк.
static std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!readLineUtf8(std::cin, s))
        throw NoteException(ErrorCode::InputError, "Ввод завершён (конец потока ввода).");
    return s;
}

// Целое число из диапазона [minV, maxV]; при ошибке просит повторить
static int readInt(const std::string& prompt, int minV, int maxV) {
    while (true) {
        std::string s = readLine(prompt);
        std::istringstream iss(s);
        int v;
        std::string rest;
        if ((iss >> v) && !(iss >> rest) && v >= minV && v <= maxV) return v;
        std::cout << "Ошибка: введите целое число от " << minV << " до " << maxV << "." << std::endl;
    }
}

// Выполняет действие, пока оно не пройдет без исключения NoteException
// (ошибка ввода данных -> сообщение и повтор). Конец ввода пробрасывается наверх.
static void retry(const std::function<void()>& action) {
    while (true) {
        try {
            action();
            return;
        } catch (const NoteException& e) {
            if (e.getCode() == ErrorCode::InputError) throw;
            std::cout << "Ошибка: " << e.what() << " Повторите ввод." << std::endl;
        }
    }
}

// ---------- часть 1: телефонная книга ----------
static void showList(const NoteList& list) {
    std::cout << "Записей: " << list.getSize()
              << ", упорядочены по телефону: " << (list.isSorted() ? "да" : "нет") << "\n"
              << list << std::endl;
}

// Если порядок нарушен, предлагает упорядочить записи
static void offerSort(NoteList& list) {
    if (list.isSorted()) return;
    std::cout << "Внимание: записи не упорядочены по первым трём цифрам телефона." << std::endl;
    if (readInt("Упорядочить сейчас? (1 - да, 0 - нет): ", 0, 1) == 1) {
        list.sort();
        std::cout << "Список упорядочен." << std::endl;
    }
}

static void addRecord(NoteList& list, bool atPosition) {
    int pos = list.getSize();
    if (atPosition) {
        int maxPos = list.getSize() + 1;
        pos = readInt("Позиция вставки (1.." + std::to_string(maxPos) + "): ", 1, maxPos) - 1;
    }
    std::cout << "Введите данные новой записи:" << std::endl;
    Note n;
    std::cin >> n;                  // перегруженный оператор извлечения
    list.insert(pos, n);
    std::cout << "Запись добавлена на позицию " << (pos + 1) << "." << std::endl;
    offerSort(list);
}

static void editRecord(NoteList& list) {
    if (list.isEmpty())
        throw NoteException(ErrorCode::EmptyList, "Список записей пуст: нечего редактировать.");
    int num = readInt("Номер записи (1.." + std::to_string(list.getSize()) + "): ",
                      1, list.getSize());
    Note& n = list[num - 1];
    std::cout << "Текущая запись: " << n << std::endl;
    std::cout << "Что изменить?\n"
              << "  1. Фамилию\n  2. Имя\n  3. Телефон\n  4. Дату рождения\n"
              << "  5. Всю запись целиком\n  0. Отмена" << std::endl;
    int field = readInt("Ваш выбор: ", 0, 5);
    switch (field) {
        case 1: retry([&]() { n.setSurname(readLine("Новая фамилия: ")); }); break;
        case 2: retry([&]() { n.setName(readLine("Новое имя: ")); }); break;
        case 3: retry([&]() { n.setPhone(readLine("Новый телефон: ")); }); break;
        case 4: retry([&]() {
                    int d, m, y;
                    Note::parseDate(readLine("Новая дата рождения (ДД.ММ.ГГГГ): "), d, m, y);
                    n.setBirth(d, m, y);
                });
                break;
        case 5: {
            std::cout << "Введите новые данные записи:" << std::endl;
            Note tmp;
            std::cin >> tmp;
            n = tmp;                // перегруженный оператор присваивания
            break;
        }
        default: std::cout << "Отменено." << std::endl; return;
    }
    std::cout << "Запись изменена: " << n << std::endl;
    offerSort(list);
}

static void deleteRecord(NoteList& list) {
    if (list.isEmpty())
        throw NoteException(ErrorCode::EmptyList, "Список записей пуст: нечего удалять.");
    int num = readInt("Номер удаляемой записи (1.." + std::to_string(list.getSize()) + "): ",
                      1, list.getSize());
    std::cout << "Удаляется: " << list[num - 1] << std::endl;
    list.remove(num - 1);
    std::cout << "Запись удалена." << std::endl;
}

static void searchRecord(const NoteList& list) {
    std::string surname = readLine("Введите фамилию для поиска: ");
    Note::validateText(surname, "Фамилия");
    int count = 0;
    int* found = list.findBySurname(surname, count);
    if (found == nullptr) {
        std::cout << "Человек с фамилией \"" << surname << "\" не найден." << std::endl;
        return;
    }
    std::cout << "Найдено записей: " << count << std::endl;
    for (int i = 0; i < count; ++i)
        std::cout << "  " << (found[i] + 1) << ". " << list[found[i]] << std::endl;
    delete[] found;
}

// Показывает работу конструктора копирования и оператора присваивания списка
static void demoCopy(const NoteList& list) {
    std::cout << "--- Конструктор копирования списка ---" << std::endl;
    NoteList copy(list);
    std::cout << "--- Оператор присваивания списка ---" << std::endl;
    NoteList assigned;
    assigned = list;
    std::cout << "Копия:\n" << copy << std::endl;
    std::cout << "--- Конец функции: уничтожаются копии ---" << std::endl;
}

static void phoneBookMenu(NoteList& list) {
    while (true) {
        std::cout << "\n=== Телефонная книга ===\n"
                  << " 1. Показать все записи\n"
                  << " 2. Добавить запись в конец\n"
                  << " 3. Добавить запись на выбранную позицию\n"
                  << " 4. Редактировать запись\n"
                  << " 5. Удалить запись\n"
                  << " 6. Упорядочить по первым трём цифрам телефона\n"
                  << " 7. Найти человека по фамилии\n"
                  << " 8. Демонстрация копирования списка\n"
                  << " 0. Назад" << std::endl;
        int choice = readInt("Ваш выбор: ", 0, 8);
        if (choice == 0) return;
        try {
            switch (choice) {
                case 1: showList(list); break;
                case 2: addRecord(list, false); break;
                case 3: addRecord(list, true); break;
                case 4: editRecord(list); break;
                case 5: deleteRecord(list); break;
                case 6: list.sort(); std::cout << "Список упорядочен." << std::endl; break;
                case 7: searchRecord(list); break;
                case 8: demoCopy(list); break;
            }
        } catch (const NoteException& e) {
            if (e.getCode() == ErrorCode::InputError) throw;
            std::cout << "Ошибка: " << e.what() << std::endl;
        } catch (const std::exception& e) {
            std::cout << "Системная ошибка: " << e.what() << std::endl;
        }
    }
}

// ---------- часть 2: обработка текстового файла ----------
static void textMenu(TextProcessor& tp) {
    while (true) {
        std::cout << "\n=== Обработка текста из файла ===\n"
                  << " Текущее состояние: " << tp << "\n"
                  << " 1. Указать имя файла\n"
                  << " 2. Прочитать файл\n"
                  << " 3. Показать исходный текст\n"
                  << " 4. Показать результат (цифры -> слова, предложения с новой строки)\n"
                  << " 0. Назад" << std::endl;
        int choice = readInt("Ваш выбор: ", 0, 4);
        if (choice == 0) return;
        try {
            switch (choice) {
                case 1: tp.setFileName(readLine("Имя файла (например, text.txt): ")); break;
                case 2: tp.loadFromFile();
                        std::cout << "Файл прочитан: " << tp.getLength() << " байт." << std::endl;
                        break;
                case 3: if (!tp.isLoaded())
                            throw NoteException(ErrorCode::FileError, "Текст не загружен: сначала прочитайте файл.");
                        std::cout << "--- исходный текст ---\n" << tp.getText() << "\n--- конец ---" << std::endl;
                        break;
                case 4: std::cout << "--- результат ---\n" << tp.replaceDigits() << "--- конец ---" << std::endl;
                        break;
            }
        } catch (const NoteException& e) {
            if (e.getCode() == ErrorCode::InputError) throw;
            std::cout << "Ошибка: " << e.what() << std::endl;
        } catch (const std::exception& e) {
            std::cout << "Системная ошибка: " << e.what() << std::endl;
        }
    }
}

// ---------- точка входа ----------
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);    // русский язык в консоли Windows
    SetConsoleCP(CP_UTF8);
#endif
    try {
        NoteList list;
        TextProcessor tp;
        while (true) {
            std::cout << "\n===== Лабораторная работа №2, вариант 14 =====\n"
                      << " 1. Телефонная книга (часть 1)\n"
                      << " 2. Обработка текста из файла (часть 2)\n"
                      << " 0. Выход" << std::endl;
            int choice = readInt("Ваш выбор: ", 0, 2);
            if (choice == 0) break;
            if (choice == 1) phoneBookMenu(list);
            else textMenu(tp);
        }
        std::cout << "Завершение работы." << std::endl;
    } catch (const NoteException& e) {
        std::cout << "\nРабота прервана: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
