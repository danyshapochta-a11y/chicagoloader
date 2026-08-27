#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <windows.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

namespace fs = std::filesystem;

// Функция для оформления в стиле Chicago (фиолетово-черный Dark Mode)
void PrintHeader() {
    system("cls");
    system("color 05"); // Темный фон (0), фиолетовый текст (5)

    std::cout << "\n========================================\n";
    std::cout << "      [CHICAGO LAUNCHER v1.0]          \n";
    std::cout << "      Dark & Purple Edition            \n";
    std::cout << "========================================\n\n";
}

// Генерация уникального HWID на основе серийного номера диска C:\ для защиты
std::string GetMachineHWID() {
    DWORD volumeSerial = 0;
    GetVolumeInformationA("C:\\", NULL, 0, &volumeSerial, NULL, NULL, NULL, 0);
    return "HWID-" + std::to_string(volumeSerial);
}

// 1. Создание папок лаунчера
bool CreateClientDirectories() {
    try {
        fs::path rootDir = "C:\\chicago";
        fs::path modsDir = rootDir / "mods";
        fs::path binDir = rootDir / "bin";

        fs::create_directories(modsDir);
        fs::create_directories(binDir);

        std::cout << "[+] Папки C:\\chicago успешно инициализированы.\n";
        return true;
    }
    catch (const fs::filesystem_error& e) {
        std::cerr << "[-] Ошибка файловой системы: " << e.what() << '\n';
        return false;
    }
}

// 2. Скачивание защищенного мода с сервера
bool DownloadFile(LPCWSTR serverHost, LPCWSTR apiPath, const std::string& outputPath) {
    HINTERNET hSession = WinHttpOpen(L"ChicagoLauncher/1.0", 
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 
                                     WINHTTP_NO_PROXY_NAME, 
                                     WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return false;

    HINTERNET hConnect = WinHttpConnect(hSession, serverHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        return false;
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", apiPath, 
                                          NULL, WINHTTP_NO_REFERER, 
                                          WINHTTP_DEFAULT_ACCEPT_TYPES, 
                                          WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return false;
    }

    bool success = false;
    if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_RES, 0, 0, 0) &&
        WinHttpReceiveResponse(hRequest, NULL)) {
        
        std::ofstream outFile(outputPath, std::ios::binary);
        if (outFile.is_open()) {
            DWORD bytesRead = 0;
            std::vector<char> buffer(8192);
            
            while (WinHttpReadData(hRequest, buffer.data(), (DWORD)buffer.size(), &bytesRead) && bytesRead > 0) {
                outFile.write(buffer.data(), bytesRead);
                bytesRead = 0;
            }
            outFile.close();
            success = true;
        }
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return success;
}

// 3. Авторизация и проверка подписки через Flask API (/api/check_key)
bool AuthorizeUser(const std::string& username, const std::string& password, const std::string& hwid) {
    std::cout << "[*] Авторизация на сервере Chicago...\n";

    LPCWSTR serverHost = L"zefirr.pythonanywhere.com"; 
    LPCWSTR apiPath = L"/api/check_key";

    HINTERNET hSession = WinHttpOpen(L"ChicagoLauncher/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0);
    if (!hSession) return false;

    HINTERNET hConnect = WinHttpConnect(hSession, serverHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return false; }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", apiPath, NULL, WINHTTP_NO_REFERER, NULL, WINHTTP_FLAG_SECURE);
    if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return false; }

    std::string jsonData = "{\"username\":\"" + username + "\",\"password\":\"" + password + "\",\"hwid\":\"" + hwid + "\"}";
    LPCWSTR headers = L"Content-Type: application/json\r\n";

    bool isAuthorized = false;
    if (WinHttpSendRequest(hRequest, headers, (DWORD)-1, (LPVOID)jsonData.c_str(), (DWORD)jsonData.length(), (DWORD)jsonData.length(), 0) &&
        WinHttpReceiveResponse(hRequest, NULL)) {
        
        DWORD bytesRead = 0;
        std::vector<char> responseBuffer(4096);
        std::string serverResponse = "";

        while (WinHttpReadData(hRequest, responseBuffer.data(), (DWORD)responseBuffer.size(), &bytesRead) && bytesRead > 0) {
            serverResponse.append(responseBuffer.data(), bytesRead);
            bytesRead = 0;
        }

        if (serverResponse.find("\"status\":\"success\"") != std::string::npos) {
            isAuthorized = true;
            std::cout << "[+] Доступ разрешен!\n";
        } else {
            std::cout << "[-] Ошибка сервера: " << serverResponse << "\n";
        }
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    return isAuthorized;
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    PrintHeader();

    // Шаг 1: Создаем папки
    if (!CreateClientDirectories()) {
        std::cout << "[-] Не удалось создать папки клиента!\n";
        system("pause");
        return 1;
    }

    // Шаг 2: Ввод данных для входа
    std::string username, password;
    std::cout << "Логин: ";
    std::cin >> username;
    std::cout << "Пароль: ";
    std::cin >> password;

    std::string hwid = GetMachineHWID();

    // Шаг 3: Проверка через сайт
    if (!AuthorizeUser(username, password, hwid)) {
        std::cout << "\n[-] Вход отклонен: неверные данные, нет подписки или чужой HWID.\n\n";
        system("pause");
        return 0;
    }

    // Шаг 4: Скачивание обфусцированного мода chicagoOBF.jar в папку клиента
    std::cout << "\n[*] Скачивание защищенного клиента...\n";
    
    LPCWSTR server = L"zefirr.pythonanywhere.com"; 
    LPCWSTR modPath = L"/static/chicagoOBF.jar";          
    std::string destination = "C:\\chicago\\mods\\chicago.jar"; // Переименуем в чистый chicago.jar для Fabric

    if (DownloadFile(server, modPath, destination)) {
        std::cout << "[+] Мод успешно загружен в C:\\chicago\\mods\\chicago.jar\n";
    } else {
        std::cout << "[-] Не удалось скачать файл мода с сервера.\n";
    }

    std::cout << "\n[+] Всё готово! Авторизация прошла, файл на месте.\n";
    system("pause");
    return 0;
}