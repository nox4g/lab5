#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#ifdef _WIN32
#include <windows.h>
#endif

constexpr int MaxStudents = 200;
constexpr int TextCapacity = 64;
constexpr int GradeCount = 5;
constexpr int MinGrade = 1;
constexpr int MaxGrade = 5;

struct Student {
    char surname[TextCapacity];
    char name[TextCapacity];
    std::int32_t grades[GradeCount];
};

struct SurnameAverage {
    char surname[TextCapacity];
    double average;
};

static_assert(CHAR_BIT == 8);
static_assert(std::is_trivially_copyable_v<Student>);
static_assert(sizeof(Student) == 148);

using Students = std::array<Student, MaxStudents>;
using Averages = std::array<SurnameAverage, MaxStudents>;

const std::u32string UkrainianAlphabet = U"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя";
const std::u32string UkrainianUppercase = U"АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
const std::u32string LatinAlphabet = U"abcdefghijklmnopqrstuvwxyz";
const std::u32string Vowels = U"аеєиіїоуюяaeiouy";

char32_t readUtf8(const std::string& text, std::size_t& position) {
    const auto first = static_cast<unsigned char>(text[position++]);
    if (first < 0x80) {
        return first;
    }
    // Усі дозволені літери та роздільники займають не більше трьох байтів.
    if (first < 0xC2 || first >= 0xF0) {
        throw std::range_error("Unsupported UTF-8");
    }

    const int tailSize = first < 0xE0 ? 1 : 2;
    char32_t letter = first & (tailSize == 1 ? 0x1F : 0x0F);
    for (int i = 0; i < tailSize; ++i) {
        if (position == text.size()) {
            throw std::range_error("Incomplete UTF-8");
        }
        const auto tail = static_cast<unsigned char>(text[position++]);
        if ((tail & 0xC0) != 0x80) {
            throw std::range_error("Invalid UTF-8");
        }
        letter = (letter << 6) | (tail & 0x3F);
    }
    if (tailSize == 2 && letter < 0x800) {
        throw std::range_error("Invalid UTF-8");
    }
    return letter;
}

std::string letterToUtf8(char32_t letter) {
    // Латинські літери мають один байт, українські — два.
    if (letter < 0x80) {
        return std::string(1, static_cast<char>(letter));
    }
    return {static_cast<char>(0xC0 | (letter >> 6)),
            static_cast<char>(0x80 | (letter & 0x3F))};
}

std::u32string normalize(const std::string& text) {
    std::u32string result;
    for (std::size_t position = 0; position < text.size();) {
        char32_t letter = readUtf8(text, position);
        if (letter == U' ' || letter == U'-' || letter == U'\'' ||
            letter == U'’' || letter == U'ʼ' || letter == U'\x60') {
            continue;
        }

        const auto ukrainianIndex = UkrainianUppercase.find(letter);
        if (ukrainianIndex != std::u32string::npos) {
            letter = UkrainianAlphabet[ukrainianIndex];
        } else if (letter >= U'A' && letter <= U'Z') {
            letter = U'a' + (letter - U'A');
        }

        if (UkrainianAlphabet.find(letter) == std::u32string::npos &&
            LatinAlphabet.find(letter) == std::u32string::npos) {
            throw std::range_error("Unsupported letter");
        }
        result += letter;
    }
    return result;
}

bool validName(const std::string& text) {
    if (text.empty() || text.size() >= TextCapacity) {
        return false;
    }

    try {
        return !normalize(text).empty();
    } catch (const std::range_error&) {
        return false;
    }
}

bool readNumber(const char* prompt, int min, int max, int& value) {
    std::string line;
    while (std::cout << prompt && std::getline(std::cin, line)) {
        std::istringstream input(line);
        if (input >> value && (input >> std::ws).eof() && value >= min && value <= max) {
            return true;
        }
        std::cout << "Введіть ціле число від " << min << " до " << max << ".\n";
    }
    return false;
}

bool readStudent(Student& student) {
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream input(line);
        std::string surname;
        std::string name;
        Student record{};

        if (input >> std::quoted(surname) >> std::quoted(name) &&
            validName(surname) && validName(name)) {
            bool validGrades = true;
            for (auto& grade : record.grades) {
                std::string token;
                if (!(input >> token) || token.size() != 1 ||
                    token[0] < '0' + MinGrade || token[0] > '0' + MaxGrade) {
                    validGrades = false;
                    break;
                }
                grade = token[0] - '0';
            }

            if (validGrades && (input >> std::ws).eof()) {
                std::strcpy(record.surname, surname.c_str());
                std::strcpy(record.name, name.c_str());
                student = record;
                return true;
            }
        }

        std::cout << "Повторіть запис. Потрібні прізвище, ім’я і "
                  << GradeCount << " оцінок від " << MinGrade << " до " << MaxGrade
                  << ". Прізвище й ім’я мають містити до "
                  << TextCapacity - 1 << " байтів кожне.\n> ";
    }
    return false;
}

void fillRandom(Students& students, int count, std::mt19937& generator) {
    constexpr std::array surnames{
        "Бондар", "Гончар", "Гриценко", "Ґалаґан", "Дорошенко", "Ємець",
        "Іваненко", "Коваль", "Кравченко", "Лисенко", "Мельник", "Олійник",
        "Петренко", "Романюк", "Ткаченко", "Шевченко"
    };
    constexpr std::array names{
        "Андрій", "Богдан", "Вікторія", "Дарина", "Дмитро", "Іван", "Ірина",
        "Катерина", "Марія", "Мар’ян", "Назар", "Олександр", "Олена", "Юлія"
    };

    // Кожен номер відповідає одній унікальній парі прізвища та імені.
    std::array<std::size_t, surnames.size() * names.size()> combinations{};
    std::iota(combinations.begin(), combinations.end(), std::size_t{0});
    std::shuffle(combinations.begin(), combinations.end(), generator);

    std::uniform_int_distribution<int> randomGrade(MinGrade, MaxGrade);
    for (int i = 0; i < count; ++i) {
        const auto pair = combinations[i];
        Student record{};
        std::strcpy(record.surname, surnames[pair / names.size()]);
        std::strcpy(record.name, names[pair % names.size()]);
        for (auto& grade : record.grades) {
            grade = randomGrade(generator);
        }
        students[i] = record;
    }
}

void printStudents(const Students& students, int count) {
    for (int i = 0; i < count; ++i) {
        const Student& student = students[i];
        std::cout << i + 1 << ". " << student.surname << ' ' << student.name << " |";
        for (auto grade : student.grades) {
            std::cout << ' ' << grade;
        }
        std::cout << '\n';
    }
}

std::u32string surnameSortKey(const char* surname) {
    auto key = normalize(surname);
    for (char32_t& letter : key) {
        const auto index = UkrainianAlphabet.find(letter);
        if (index != std::u32string::npos) {
            letter = static_cast<char32_t>(index);
        }
    }
    return key;
}

void sortBySurname(Students& students, int count) {
    std::stable_sort(students.begin(), students.begin() + count,
                     [](const Student& left, const Student& right) {
        const auto leftKey = surnameSortKey(left.surname);
        const auto rightKey = surnameSortKey(right.surname);
        if (leftKey == rightKey) {
            return std::strcmp(left.surname, right.surname) < 0;
        }
        return leftKey < rightKey;
    });
}

int calculateAverages(const Students& students, int count, Averages& averages) {
    // Відсортована копія збирає однакові прізвища поруч.
    Students sorted = students;
    sortBySurname(sorted, count);

    int averageCount = 0;
    for (int first = 0; first < count;) {
        int next = first;
        int sum = 0;
        do {
            for (auto grade : sorted[next].grades) {
                sum += grade;
            }
            ++next;
        } while (next < count && std::strcmp(sorted[first].surname, sorted[next].surname) == 0);

        auto& result = averages[averageCount++];
        std::strcpy(result.surname, sorted[first].surname);
        result.average = static_cast<double>(sum) / ((next - first) * GradeCount);
        first = next;
    }
    return averageCount;
}

bool isVowel(char32_t letter) {
    return Vowels.find(letter) != std::u32string::npos;
}

void analyzeNames(const Students& students, int count) {
    for (int studentIndex = 0; studentIndex < count; ++studentIndex) {
        const Student& student = students[studentIndex];
        const auto surname = normalize(student.surname);
        const auto name = normalize(student.name);
        std::cout << '\n' << student.surname << ' ' << student.name
                  << "\nЛітера | Кількість | Перший індекс | Останній індекс\n";

        for (std::size_t i = 0; i < name.size(); ++i) {
            const char32_t letter = name[i];
            if (name.find(letter) != i) {
                continue;
            }
            const auto first = surname.find(letter);
            const auto last = surname.rfind(letter);
            std::cout << letterToUtf8(letter) << " | "
                      << std::count(surname.begin(), surname.end(), letter) << " | "
                      << (first == std::u32string::npos ? -1 : static_cast<int>(first)) << " | "
                      << (last == std::u32string::npos ? -1 : static_cast<int>(last)) << '\n';
        }

        const auto vowels = std::count_if(surname.begin(), surname.end(), isVowel);
        const auto consonants = std::count_if(name.begin(), name.end(), [](char32_t letter) {
            return letter != U'ь' && !isVowel(letter);
        });
        const double vowelShare = static_cast<double>(vowels) / surname.size();
        std::cout << "Частка голосних у прізвищі: " << std::fixed << std::setprecision(3)
                  << vowelShare << " (" << std::setprecision(1) << 100 * vowelShare << " %)\n"
                  << "Кількість приголосних в імені: " << consonants << '\n';
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    Students students{};
    int count = 0;
    std::mt19937 generator(std::random_device{}());

    while (true) {
        std::cout << "\nМеню\n"
                  << "1. Заповнити масив з клавіатури\n"
                  << "2. Заповнити масив випадково\n"
                  << "3. Вивести список студентів\n"
                  << "4. Впорядкувати записи за прізвищами\n"
                  << "5. Побудувати масив середніх балів за прізвищами\n"
                  << "6. Проаналізувати імена та прізвища\n"
                  << "7. Показати розмір запису в байтах\n"
                  << "0. Вихід\n";

        int choice;
        if (!readNumber("Ваш вибір: ", 0, 7, choice) || choice == 0) {
            return 0;
        }

        if (choice >= 3 && choice <= 6 && count == 0) {
            std::cout << "Спочатку заповніть масив (пункт 1 або 2).\n";
            continue;
        }

        switch (choice) {
            case 1:
            case 2: {
                int newCount;
                if (!readNumber("Введіть кількість студентів: ", 1, MaxStudents, newCount)) {
                    return 0;
                }

                if (choice == 1) {
                    std::cout << "Кожен запис вводьте одним рядком. Приклад:\n"
                              << "Коваль Марія 5 4 5 3 4\n"
                              << "Якщо прізвище або ім’я містить пробіл, візьміть його в подвійні лапки.\n";
                    for (int i = 0; i < newCount; ++i) {
                        std::cout << "Запис " << i + 1 << ": ";
                        if (!readStudent(students[i])) {
                            return 0;
                        }
                    }
                } else {
                    fillRandom(students, newCount, generator);
                }

                count = newCount;
                std::cout << "Заповнено записів: " << count << '\n';
                break;
            }
            case 3:
                printStudents(students, count);
                break;
            case 4:
                sortBySurname(students, count);
                std::cout << "Записи впорядковано. Перегляд списку — пункт 3.\n";
                break;
            case 5: {
                Averages averages{};
                const int averageCount = calculateAverages(students, count, averages);
                std::cout << "Прізвище | Середній бал\n";
                for (int i = 0; i < averageCount; ++i) {
                    std::cout << averages[i].surname << " | " << std::fixed << std::setprecision(2)
                              << averages[i].average << '\n';
                }
                break;
            }
            case 6:
                std::cout << "Індекси рахуються з 0 у нормалізованому прізвищі. "
                          << "-1 означає, що літери немає.\n";
                analyzeNames(students, count);
                break;
            case 7:
                std::cout << "Прізвище: " << sizeof(Student::surname) << " байтів\n"
                          << "Ім’я: " << sizeof(Student::name) << " байтів\n"
                          << "Оцінки: " << GradeCount << " × " << sizeof(std::int32_t)
                          << " = " << sizeof(Student::grades) << " байтів\n"
                          << "Розмір одного запису (sizeof(Student)): " << sizeof(Student) << " байтів\n"
                          << "Розмір " << count << " активних записів: "
                          << count * sizeof(Student) << " байтів\n";
                break;
        }3
    }
}
