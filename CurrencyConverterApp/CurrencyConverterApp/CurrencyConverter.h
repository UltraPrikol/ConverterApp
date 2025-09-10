#pragma once // чтобы не было повторных включений

#include <string> // для std::string
#include <vector> // для std::vector
#include <map>    // для std::map
#include <optional> // для std::optional

#include "json.hpp" // наша json библиотека

// для WinHTTP
#include <windows.h> // основные функции WinAPI
#include <winhttp.h> // функции для HTTP запросов
#include <wininet.h>


class CurrencyConverter {
public:
    // конструктор с api ключом
    explicit CurrencyConverter(const std::string& apiKey);

    // получить список валют
    std::map<std::string, std::string> getAvailableCurrencies();

    // конвертировать сумму
    std::optional<double> convert(double amount, const std::string& fromCurrency, const std::string& toCurrency);

    ~CurrencyConverter();

private:
    std::string m_apiKey; // наш api ключ
    std::string m_baseUrl; // базовый url api

    // хэндл сессии winhttp
    HINTERNET m_hSession;

    // вспомогательная функция для HTTP GET запросов
    // возвращает json или бросает исключение
    nlohmann::json makeApiRequest(const std::string& endpoint);

    // вспомогательная функция для обработки api ошибок
    void handleApiError(const nlohmann::json& jsonResponse);

    // кеш для списка валют
    std::map<std::string, std::string> m_cachedCurrencies;
};