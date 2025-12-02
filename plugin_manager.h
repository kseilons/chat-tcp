/*
 * Менеджер загрузки и управления плагинами
 * Загружает .so библиотеки и вызывает функции плагинов
 */

#ifndef PLUGIN_MANAGER_H
#define PLUGIN_MANAGER_H

#include <string>
#include <mutex>

class PluginManager {
private:
    void* plugin_handle;  // Хэндл загруженной библиотеки
    std::mutex plugin_mutex;  // Потокобезопасность
    
    // Указатели на функции плагина
    void (*plugin_init_func)();
    void (*plugin_cleanup_func)();
    const char* (*get_command_name_func)();
    const char* (*process_message_func)(const char*, const char*);
    const char* (*handle_command_func)(const char*, const char*);
    
    std::string command_name;  // Кэшированное имя команды
    
public:
    PluginManager();
    ~PluginManager();
    
    /**
     * Загрузить плагин из .so файла
     * @param path - путь к .so библиотеке
     * @param error_msg - сообщение об ошибке (если есть)
     * @return true если загрузка успешна
     */
    bool load_plugin(const std::string& path, std::string& error_msg);
    
    /**
     * Выгрузить текущий плагин
     */
    void unload_plugin();
    
    /**
     * Проверить, загружен ли плагин
     */
    bool is_plugin_loaded() const;
    
    /**
     * Получить имя команды, которую обрабатывает плагин
     * @return имя команды без # (например, "log") или пустая строка
     */
    std::string get_command_name() const;
    
    /**
     * Обработать сообщение через плагин
     * @param message - исходное сообщение
     * @param sender - никнейм отправителя
     * @return обработанное сообщение или исходное, если плагин не загружен
     */
    std::string process_message(const std::string& message, const std::string& sender);
    
    /**
     * Обработать команду через плагин
     * @param command - команда с аргументами
     * @param sender - никнейм отправителя
     * @return ответ на команду или пустая строка если команда не обработана
     */
    std::string handle_command(const std::string& command, const std::string& sender);
};

#endif // PLUGIN_MANAGER_H
