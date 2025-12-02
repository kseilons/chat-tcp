/*
 * Компилятор плагинов
 * Компилирует C++ код в .so библиотеку
 */

#ifndef PLUGIN_COMPILER_H
#define PLUGIN_COMPILER_H

#include <string>

class PluginCompiler {
public:
    /**
     * Скомпилировать плагин из исходного кода
     * @param source_code - исходный код на C++
     * @param output_path - путь для выходного .so файла
     * @param error_output - сообщения компилятора (ошибки/предупреждения)
     * @return true если компиляция успешна
     */
    static bool compile_plugin(const std::string& source_code, 
                              const std::string& output_path,
                              std::string& error_output);
    
private:
    /**
     * Выполнить команду и захватить вывод
     * @param command - команда для выполнения
     * @param output - захваченный вывод
     * @return код возврата команды
     */
    static int execute_command(const std::string& command, std::string& output);
    
    /**
     * Создать директории если не существуют
     */
    static bool ensure_directory_exists(const std::string& path);
};

#endif // PLUGIN_COMPILER_H
