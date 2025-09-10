#include "CurrencyConverter.h"
#include <iostream>  // для std::cout, std::cerr
#include <stdexcept> // для std::runtime_error
#include <vector>    // для работы с данными запроса/ответа
#include <algorithm> // для std::transform (понадобится для toUpper)

// конструктор
CurrencyConverter::CurrencyConverter(const std::string& apiKey)
    : m_apiKey(apiKey), m_baseUrl("https://v6.exchangerate-api.com/v6/") {
    // инициализируем WinHTTP сессию
    // userAgent - строка, которую отправляем серверу, можно что угодно
    m_hSession = WinHttpOpen(
        L"CurrencyConverterApp/1.0", // userAgent
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, // использовать настройки прокси по умолчанию
        WINHTTP_NO_PROXY_NAME, // нет имени прокси
        WINHTTP_NO_PROXY_BYPASS, // нет байпаса прокси
        0 // флаги
    );

    if (m_hSession == NULL) {
        throw std::runtime_error("не удалось открыть WinHTTP сессию, код ошибки: " + std::to_string(GetLastError()));
    }
}

// деструктор
CurrencyConverter::~CurrencyConverter() {
    if (m_hSession != NULL) {
        WinHttpCloseHandle(m_hSession); // закрываем сессию WinHTTP
    }
}

// вспомогательная функция для выполнения HTTP GET запросов
nlohmann::json CurrencyConverter::makeApiRequest(const std::string& endpoint) {
    // Формируем полный URL для отладочного вывода (если потребуется в будущем)
    // std::string fullUrlForDebug = m_baseUrl + m_apiKey + endpoint;
    // std::cout << "DEBUG: Requesting URL: " << fullUrlForDebug << std::endl;

    // --- ИСПРАВЛЕНИЕ: Разделение хоста и пути для WinHTTP ---
    // Хост: "v6.exchangerate-api.com"
    // Путь: "/v6/YOUR_API_KEY/YOUR_ENDPOINT"

    std::string hostString = "v6.exchangerate-api.com";
    std::string pathString = "/v6/" + m_apiKey + endpoint; // Путь включает ключ и endpoint

    // Преобразуем std::string хоста в std::wstring
    int wchars_num_host = MultiByteToWideChar(CP_UTF8, 0, hostString.c_str(), -1, NULL, 0);
    std::vector<wchar_t> w_host(wchars_num_host);
    MultiByteToWideChar(CP_UTF8, 0, hostString.c_str(), -1, w_host.data(), wchars_num_host);
    std::wstring ws_host(w_host.data());

    // Преобразуем std::string пути в std::wstring
    int wchars_num_path = MultiByteToWideChar(CP_UTF8, 0, pathString.c_str(), -1, NULL, 0);
    std::vector<wchar_t> w_path(wchars_num_path);
    MultiByteToWideChar(CP_UTF8, 0, pathString.c_str(), -1, w_path.data(), wchars_num_path);
    std::wstring ws_path(w_path.data());

    // открываем соединение
    HINTERNET hConnect = WinHttpConnect(m_hSession,
        ws_host.c_str(), // <-- Теперь здесь только ХОСТ!
        INTERNET_DEFAULT_HTTPS_PORT, // порт для HTTPS
        0); // флаги
    if (hConnect == NULL) {
        // Добавляем GetLastError() для более подробной информации
        throw std::runtime_error("не удалось подключиться к серверу (WinHttpConnect), код ошибки: " + std::to_string(GetLastError()));
    }

    // открываем запрос
    HINTERNET hRequest = WinHttpOpenRequest(hConnect,
        L"GET", // метод GET
        ws_path.c_str(), // <-- Теперь здесь ПУТЬ!
        NULL, // версия http
        NULL, // нет реферера
        NULL, // Использование NULL вместо WINHTTP_DEFAULT_ACCEPT_TYPES
        WINHTTP_FLAG_SECURE); // использовать SSL/TLS (HTTPS)
    if (hRequest == NULL) {
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("не удалось открыть HTTP запрос (WinHttpOpenRequest), код ошибки: " + std::to_string(GetLastError()));
    }

    // отправляем запрос
    BOOL bSendRequest = WinHttpSendRequest(hRequest,
        WINHTTP_NO_ADDITIONAL_HEADERS, 0,
        WINHTTP_NO_REQUEST_DATA, 0,
        0, // total size of request data
        0 // context
    );
    if (!bSendRequest) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("не удалось отправить HTTP запрос (WinHttpSendRequest), код ошибки: " + std::to_string(GetLastError()));
    }

    // ждем ответа
    BOOL bReceiveResponse = WinHttpReceiveResponse(hRequest, NULL);
    if (!bReceiveResponse) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("не удалось получить HTTP ответ (WinHttpReceiveResponse), код ошибки: " + std::to_string(GetLastError()));
    }

    // читаем ответ
    std::string responseBody;
    DWORD dwBytesRead = 0;
    DWORD dwTotalBytesAvailable = 0;

    do {
        // узнаем сколько байт доступно
        WinHttpQueryDataAvailable(hRequest, &dwTotalBytesAvailable);
        if (dwTotalBytesAvailable == 0) break;

        std::vector<char> buffer(dwTotalBytesAvailable + 1); // буфер для чтения
        ZeroMemory(buffer.data(), dwTotalBytesAvailable + 1);

        // читаем данные
        WinHttpReadData(hRequest,
            (LPVOID)buffer.data(),
            dwTotalBytesAvailable,
            &dwBytesRead);

        if (dwBytesRead == 0) break;

        responseBody.append(buffer.data(), dwBytesRead); // добавляем в строку ответа

    } while (dwBytesRead > 0);

    // закрываем хэндлы
    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);

    // Вывод полного ответа для отладки (закомментировано)
    // std::cout << "DEBUG: Raw API Response Body:\n" << responseBody << std::endl;

    // парсим JSON-ответ
    nlohmann::json jsonResponse;
    try {
        jsonResponse = nlohmann::json::parse(responseBody);
    }
    catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error("ошибка парсинга JSON: " + std::string(e.what()) + "\nтекст ответа: " + responseBody);
    }

    // обрабатываем ошибки API
    handleApiError(jsonResponse);

    return jsonResponse;
}

// вспомогательная функция для обработки api ошибок
void CurrencyConverter::handleApiError(const nlohmann::json& jsonResponse) {
    if (jsonResponse.contains("result") && jsonResponse["result"] == "error") {
        std::string errorType = jsonResponse.value("error-type", "неизвестная ошибка");
        // Вывод полного JSON-ответа при ошибке для отладки (закомментировано)
        // std::cerr << "DEBUG: Full API Error Response:\n" << jsonResponse.dump(4) << std::endl;
        throw std::runtime_error("API ошибка: " + errorType);
    }
}

// получить список доступных валют
std::map<std::string, std::string> CurrencyConverter::getAvailableCurrencies() {
    // если кеш не пустой, возвращаем его
    if (!m_cachedCurrencies.empty()) {
        return m_cachedCurrencies;
    }

    try {
        // запрашиваем endpoint "codes"
        nlohmann::json response = makeApiRequest("/codes");

        if (response.contains("supported_codes") && response["supported_codes"].is_array()) {
            for (const auto& code_pair : response["supported_codes"]) {
                if (code_pair.is_array() && code_pair.size() == 2) {
                    m_cachedCurrencies[code_pair[0].get<std::string>()] = code_pair[1].get<std::string>();
                }
            }
        }
        else {
            throw std::runtime_error("ответ API не содержит 'supported_codes' или это не массив");
        }
    }
    catch (const std::exception& e) {
        std::cerr << "ошибка при получении списка валют: " << e.what() << std::endl;
        // возвращаем пустую карту при ошибке
    }
    return m_cachedCurrencies;
}

// конвертировать валюту
std::optional<double> CurrencyConverter::convert(double amount, const std::string& fromCurrency, const std::string& toCurrency) {
    try {
        // формируем endpoint для конвертации
        std::string endpoint = "/pair/" + fromCurrency + "/" + toCurrency + "/" + std::to_string(amount);
        nlohmann::json response = makeApiRequest(endpoint);

        if (response.contains("conversion_result") && response["conversion_result"].is_number()) {
            return response["conversion_result"].get<double>();
        }
        else {
            std::cerr << "результат конвертации не найден или неверный в ответе API" << std::endl;
            return std::nullopt; // возвращаем пустое optional
        }

    }
    catch (const std::exception& e) {
        std::cerr << "ошибка во время конвертации валюты: " << e.what() << std::endl;
        return std::nullopt; // возвращаем пустое optional
    }
}