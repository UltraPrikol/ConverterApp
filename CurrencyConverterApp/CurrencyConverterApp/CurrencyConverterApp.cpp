#define NOMINMAX
#include <iostream>  // для std::cout, std::endl, std::cerr
#include <string>    // для std::string
#include <limits>    // для std::numeric_limits
#include <map>       // для std::map
#include <iomanip>   // для форматирования вывода
#include <algorithm> // для std::transform
#include <cctype>    // для ::toupper

#include "CurrencyConverter.h" // наш класс конвертера
#include <windows.h> // для SetConsoleOutputCP

// очистить буфер ввода
void clearInputBuffer() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// получить валидное число
double getValidDoubleInput(const std::string& prompt) {
    double value;
    while (true) {
        std::cout << prompt;
        std::cin >> value;
        if (std::cin.fail()) {
            std::cout << "неверный ввод, пожалуйста, введите число.\n";
            std::cin.clear();
            clearInputBuffer();
        }
        else {
            clearInputBuffer(); // очищаем оставшийся перевод строки
            return value;
        }
    }
}

// получить валидную строку (не пустую)
std::string getValidStringInput(const std::string& prompt) {
    std::string value;
    while (true) {
        std::cout << prompt;
        std::getline(std::cin, value);
        if (value.empty()) {
            std::cout << "ввод не может быть пустым, попробуйте снова.\n";
        }
        else {
            return value;
        }
    }
}

// главная функция меню
void showMenu(CurrencyConverter& converter) {
    while (true) {
        std::cout << "\n--- конвертер валют ---\n";
        std::cout << "1. конвертировать валюту\n";
        std::cout << "2. показать список доступных валют\n";
        std::cout << "3. выход\n";
        std::cout << "выберите опцию: ";

        int choice;
        std::cin >> choice;

        if (std::cin.fail()) {
            std::cout << "неверный ввод, пожалуйста, введите число от 1 до 3.\n";
            std::cin.clear();
            clearInputBuffer();
            continue;
        }
        clearInputBuffer(); // очищаем оставшийся перевод строки

        switch (choice) {
        case 1: {
            double amount = getValidDoubleInput("введите сумму для конвертации: ");
            std::string fromCurrency = getValidStringInput("введите исходную валюту (например, USD): ");
            std::string toCurrency = getValidStringInput("введите целевую валюту (например, EUR): ");

            // приводим ввод пользователя к верхнему регистру
            std::transform(fromCurrency.begin(), fromCurrency.end(), fromCurrency.begin(), ::toupper);
            std::transform(toCurrency.begin(), toCurrency.end(), toCurrency.begin(), ::toupper);

            std::cout << "выполняю конвертацию " << amount << " " << fromCurrency << " в " << toCurrency << "...\n";

            std::optional<double> result = converter.convert(amount, fromCurrency, toCurrency);

            if (result.has_value()) {
                std::cout << std::fixed << std::setprecision(2); // форматируем вывод
                std::cout << amount << " " << fromCurrency << " = " << result.value() << " " << toCurrency << std::endl;
            }
            else {
                std::cout << "не удалось выполнить конвертацию, проверьте валютные коды.\n";
            }
            break;
        }
        case 2: {
            std::cout << "\nзагрузка списка валют...\n";
            std::map<std::string, std::string> currencies = converter.getAvailableCurrencies();
            if (!currencies.empty()) {
                std::cout << "список доступных валют:\n";
                for (const auto& pair : currencies) {
                    std::cout << pair.first << " - " << pair.second << std::endl;
                }
            }
            else {
                std::cout << "не удалось получить список валют, проверьте подключение к интернету или API ключ.\n";
            }
            break;
        }
        case 3: {
            std::cout << "выход из приложения, до свидания!\n";
            return; // выход из функции меню
        }
        default: {
            std::cout << "неверный выбор, пожалуйста, введите число от 1 до 3.\n";
            break;
        }
        }
    }
}

int main() {
    // устанавливаем кодировку консоли на CP1251
    SetConsoleOutputCP(1251);

    std::string apiKey = "b1393d7dbed071799db35fc5"; 

    try {
        CurrencyConverter converter(apiKey);
        showMenu(converter);
    }
    catch (const std::exception& e) {
        std::cerr << "критическая ошибка инициализации: " << e.what() << std::endl;
        return 1; // код ошибки
    }

    return 0; // успешное завершение
}