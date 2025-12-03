/*
 * Плагин: Замена слов на их длины
 * Команда: #lengths
 * 
 * Заменяет слова в сообщениях на их длины
 * Команда #lengths включает/выключает режим для пользователя
 */

#include "../plugin_interface.h"
#include <string>
#include <map>
#include <sstream>
#include <cstring>

// Хранилище состояний: никнейм -> включен ли режим
static std::map<std::string, bool> user_modes;

// Буфер для возврата строк
static std::string result_buffer;

// Вспомогательная функция для замены слов на их длины
static std::string replace_words_with_lengths(const std::string& message) {
    if (message.empty()) {
        return message;
    }
    
    std::stringstream result;
    std::stringstream word;
    bool in_word = false;
    
    for (char c : message) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            // Пробельный символ
            if (in_word) {
                // Завершаем слово и заменяем на длину
                std::string word_str = word.str();
                if (!word_str.empty()) {
                    result << word_str.length();
                }
                word.str("");
                word.clear();
                in_word = false;
            }
            result << c;  // Сохраняем пробел
        } else {
            // Символ слова
            word << c;
            in_word = true;
        }
    }
    
    // Обрабатываем последнее слово, если есть
    if (in_word) {
        std::string word_str = word.str();
        if (!word_str.empty()) {
            result << word_str.length();
        }
    }
    
    return result.str();
}

extern "C" {

void plugin_init() {
    user_modes.clear();
}

void plugin_cleanup() {
    user_modes.clear();
}

const char* get_command_name() {
    return "lengths";  // Команда #lengths
}

const char* process_message(const char* message, const char* sender) {
    if (!message || !sender) {
        return message;
    }
    
    // Проверяем, включен ли режим для отправителя
    auto it = user_modes.find(sender);
    if (it == user_modes.end() || !it->second) {
        // Режим выключен - возвращаем сообщение без изменений
        return message;
    }
    
    // Режим включен - заменяем слова на их длины
    result_buffer = replace_words_with_lengths(message);
    return result_buffer.c_str();
}

const char* handle_command(const char* command, const char* sender) {
    if (!command || !sender) {
        return nullptr;
    }
    
    std::string cmd(command);
    
    // Убираем пробелы в начале и конце
    cmd.erase(0, cmd.find_first_not_of(" \t"));
    cmd.erase(cmd.find_last_not_of(" \t") + 1);
    
    // Проверяем, что это наша команда
    if (cmd != "lengths") {
        return nullptr;
    }
    
    // Переключаем режим для пользователя
    bool current_mode = false;
    auto it = user_modes.find(sender);
    if (it != user_modes.end()) {
        current_mode = it->second;
    }
    
    // Переключаем на противоположное значение
    user_modes[sender] = !current_mode;
    
    // Формируем ответ
    if (!current_mode) {
        result_buffer = "SYSTEM:✅ Режим замены слов на длины включен. Ваши сообщения теперь будут показывать длины слов вместо самих слов.";
    } else {
        result_buffer = "SYSTEM:❌ Режим замены слов на длины выключен. Ваши сообщения будут отображаться обычным образом.";
    }
    
    return result_buffer.c_str();
}

} // extern "C"

