/*
 * Интерфейс для плагинов чат-сервера
 * Все плагины должны реализовывать эти функции
 */

#ifndef PLUGIN_INTERFACE_H
#define PLUGIN_INTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Инициализация плагина
 * Вызывается при загрузке плагина
 */
void plugin_init();

/**
 * Очистка ресурсов плагина
 * Вызывается перед выгрузкой плагина
 */
void plugin_cleanup();

/**
 * Получить имя команды, которую обрабатывает плагин
 * @return Имя команды без # (например, "log")
 *         или nullptr если команда не нужна
 */
const char* get_command_name();

/**
 * Обработка сообщения
 * @param message - исходное сообщение
 * @param sender - никнейм отправителя
 * @return обработанное сообщение (может добавить/изменить тег)
 *         Формат: [TAG] message или оригинальное сообщение
 * 
 * Примеры:
 *   "Hello" -> "[LOGGED] Hello"
 *   "[OLD] Hello" -> "[NEW] Hello"
 */
const char* process_message(const char* message, const char* sender);

/**
 * Обработка команды
 * @param command - полная команда с аргументами (например, "log 10")
 * @param sender - никнейм отправителя
 * @return ответ на команду для отправки клиенту
 *         или nullptr если команда не обработана
 * 
 * Пример: команда "log" возвращает последние сообщения
 */
const char* handle_command(const char* command, const char* sender);

#ifdef __cplusplus
}
#endif

#endif // PLUGIN_INTERFACE_H
