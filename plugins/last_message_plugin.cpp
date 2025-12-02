/*
 * Плагин: Последнее сообщение пользователя
 * Команда: #last <никнейм>
 * 
 * Сохраняет последнее сообщение каждого пользователя
 * и выводит его по запросу
 */

#include "../plugin_interface.h"
#include <string>
#include <map>
#include <cstring>

// Хранилище последних сообщений: никнейм -> сообщение
static std::map<std::string, std::string> last_messages;

// Буфер для возврата строк
static std::string result_buffer;

extern "C" {

void plugin_init() {
    last_messages.clear();
}

void plugin_cleanup() {
    last_messages.clear();
}

const char* get_command_name() {
    return "last";  // Команда #last
}

const char* process_message(const char* message, const char* sender) {
    if (!message || !sender) {
        return message;
    }
    
    // Сохраняем последнее сообщение пользователя
    last_messages[sender] = message;
    
    // Возвращаем сообщение без изменений
    return message;
}

const char* handle_command(const char* command, const char* sender) {
    if (!command || !sender) {
        return nullptr;
    }
    
    std::string cmd(command);
    
    // Парсим команду: "last <никнейм>" или просто "last"
    std::string command_name;
    std::string target_user;
    
    size_t space_pos = cmd.find(' ');
    if (space_pos != std::string::npos) {
        command_name = cmd.substr(0, space_pos);
        target_user = cmd.substr(space_pos + 1);
        // Убираем пробелы
        target_user.erase(0, target_user.find_first_not_of(" \t"));
        target_user.erase(target_user.find_last_not_of(" \t") + 1);
    } else {
        command_name = cmd;
    }
    
    // Проверяем, что это наша команда
    if (command_name != "last") {
        return nullptr;
    }
    
    // Если не указан пользователь - показываем последнее сообщение самого отправителя
    if (target_user.empty()) {
        target_user = sender;
    }
    
    // Ищем последнее сообщение указанного пользователя
    auto it = last_messages.find(target_user);
    
    if (it == last_messages.end()) {
        result_buffer = "SYSTEM:📭 Пользователь '";
        result_buffer += target_user;
        result_buffer += "' еще не отправлял сообщений";
        return result_buffer.c_str();
    }
    
    // Формируем ответ с последним сообщением
    result_buffer = "SYSTEM:💬 Последнее сообщение от ";
    result_buffer += target_user;
    result_buffer += ":\n  \"";
    result_buffer += it->second;
    result_buffer += "\"";
    
    return result_buffer.c_str();
}

} // extern "C"
