#include "ClientSession.h"
#include <cstring>
#include <stdexcept>
#include <unistd.h>
#include <sys/time.h>
#include "Logger.h"
#include <iostream>

ClientSession::ClientSession(int clientSocket, AuthDB& authDB, Logger& logger)
    : clientSocket(clientSocket), authDB(authDB), logger(logger) {
}

ClientSession::~ClientSession() {
    if (clientSocket != -1) {
        ::close(clientSocket);
    }
}

void ClientSession::handle() {
    try {
        if (authenticate()) {
            processData();
        }
    } catch (std::exception& e) {
        logger.logError("ERROR", std::string("Client session error: ") + e.what());
    }
}


bool ClientSession::authenticate() {
    try {
        // 1. Читаем логин (текстовый формат)
        std::string login = recvString();
        std::cerr << "DEBUG: Received login: '" << login << "'" << std::endl;
        
        if (!authDB.hasLogin(login)) {
            sendString("ERR");
            logger.logError("WARNING", "Login not found: " + login);
            return false;
        }
        
        // 2. Генерируем соль (8 байт)
        std::string salt_hex = authenticator.generateSalt(); // 16 hex символов
        std::cerr << "DEBUG: Generated salt (hex): " << salt_hex << std::endl;
        
        // Конвертируем hex в 8 байт
        std::string salt_bytes;
        for (size_t i = 0; i < salt_hex.length(); i += 2) {
            unsigned char byte = (unsigned char)std::stoi(salt_hex.substr(i, 2), nullptr, 16);
            salt_bytes += (char)byte;
        }
        
        // 3. Отправляем соль в БИНАРНОМ формате (8 байт, без \n)
        sendData(salt_bytes.c_str(), salt_bytes.length());
        std::cerr << "DEBUG: Sent " << salt_bytes.length() << " bytes of salt (binary)" << std::endl;
        
        // 4. Читаем хэш (текстовый формат)
        std::string receivedHash = recvString();
        std::cerr << "DEBUG: Received hash: '" << receivedHash << "'" << std::endl;
        
        // 5. Проверяем хэш (соль в hex + пароль)
        std::string password = authDB.getPassword(login);
        if (!authenticator.verifySHA224(password, salt_hex, receivedHash)) {
            sendString("ERR");
            logger.logError("WARNING", "Invalid hash for login: " + login);
            return false;
        }
        
        // 6. Отправляем OK (текстовый формат)
        sendString("OK");
        return true;
    } catch (std::exception& e) {
        logger.logError("ERROR", std::string("Authentication error: ") + e.what());
        return false;
    }
}
void ClientSession::processData() {
    try {
        while (true) {
            uint32_t vectorSize;
            recvData(&vectorSize, sizeof(vectorSize));
            if (vectorSize == 0) {
                break;
            }
            std::vector<float> values(vectorSize);
            recvData(values.data(), vectorSize * sizeof(float));
            float result = calculator.average(values);
            sendData(&result, sizeof(result));
        }
    } catch (std::exception& e) {
        logger.logError("ERROR", std::string("Data processing error: ") + e.what());
    }
}

void ClientSession::sendData(const void* data, size_t size) {
    const char* ptr = static_cast<const char*>(data);
    size_t total = 0;
    while (total < size) {
        ssize_t sent = send(clientSocket, ptr + total, size - total, 0);
        if (sent <= 0) {
            throw std::runtime_error("Send failed");
        }
        total += sent;
    }
}

void ClientSession::recvData(void* data, size_t size) {
    char* ptr = static_cast<char*>(data);
    size_t total = 0;
    while (total < size) {
        ssize_t received = recv(clientSocket, ptr + total, size - total, 0);
        if (received <= 0) {
            throw std::runtime_error("Connection closed");
        }
        total += received;
    }
}

void ClientSession::sendString(const std::string& str) {
    // Текстовый формат: строка + \n
    std::string message = str + "\n";
    sendData(message.c_str(), message.length());
}

std::string ClientSession::recvString() {
    // Читаем строку с таймаутом 1 секунда
    // Это нужно потому что клиент может не отправлять \n
    char buf[1024];
    std::string result;
    
    // Устанавливаем таймаут 1 секунда
    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    
    while (true) {
        ssize_t rc = recv(clientSocket, buf, sizeof(buf), 0);
        if (rc <= 0) {
            // Таймаут или ошибка — считаем строку законченной
            break;
        }
        result.append(buf, rc);
        
        // Если нашли \n — конец строки
        size_t pos = result.find('\n');
        if (pos != std::string::npos) {
            result = result.substr(0, pos);
            break;
        }
    }
    
    // Убираем \r если есть
    while (!result.empty() && result.back() == '\r') {
        result.pop_back();
    }
    
    // Сбрасываем таймаут (возвращаем блокирующий режим)
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    
    return result;
}
