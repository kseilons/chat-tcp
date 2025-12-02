/*
 * Пример плагина для чат-сервера
 * Добавляет тег [LOGGED] к сообщениям
 * Обрабатывает команду #log - выводит последние сообщения
 */

#include "../plugin_interface.h"
#include <string>
#include <vector>
#include <cstring>
#include <algorithm>

// Хранилище последних сообщений
static std::vector<std::string> message_log;
static const size_t MAX_LOG_SIZE = 50;

// Буфер для возврата строк (плагин должен управлять памятью)
static std::string result_buffer;

extern "C" {

void plugin_init() {
    message_log.clear();
}

void plugin_cleanup() {
    message_log.clear();
}

const char* get_command_name() {
    return "log";  // Команда #log
}

const char* process_message(const char* message, const char* sender) {
    if (!message || !sender) {
        return message;
    }
    
    std::string msg(message);
    std::string user(sender);
    
    // Сохраняем сообщение в лог
    std::string log_entry = user + ": " + msg;
    message_log.push_back(log_entry);
    
    // Ограничиваем размер лога
    if (message_log.size() > MAX_LOG_SIZE) {
        message_log.erase(message_log.begin());
    }
    
    // Добавляем тег [LOGGED] к сообщению
    result_buffer = "[LOGGED] " + msg;
    return result_buffer.c_str();
}

const char* handle_command(const char* command, const char* sender) {
    if (!command || !sender) {
        return nullptr;
    }
    
    std::string cmd(command);
    
    // Парсим команду и аргументы
    std::string command_name;
    int num_messages = 10;  // По умолчанию последние 10 сообщений
    
    size_t space_pos = cmd.find(' ');
    if (space_pos != std::string::npos) {
        command_name = cmd.substr(0, space_pos);
        try {
            num_messages = std::stoi(cmd.substr(space_pos + 1));
        } catch (...) {
            num_messages = 10;
        }
    } else {
        command_name = cmd;
    }
    
    // Проверяем, что это наша команда
    if (command_name != "log") {
        return nullptr;
    }
    
    // Формируем ответ с последними сообщениями
    if (message_log.empty()) {
        result_buffer = "SYSTEM:📜 История сообщений пуста";
        return result_buffer.c_str();
    }
    
    result_buffer = "SYSTEM:📜 Последние сообщения:\n";
    
    // Берем последние N сообщений
    size_t start_idx = 0;
    if (message_log.size() > static_cast<size_t>(num_messages)) {
        start_idx = message_log.size() - num_messages;
    }
    
    for (size_t i = start_idx; i < message_log.size(); ++i) {
        result_buffer += "  " + std::to_string(i - start_idx + 1) + ". " + message_log[i] + "\n";
    }
    
    return result_buffer.c_str();
}

} // extern "C"
