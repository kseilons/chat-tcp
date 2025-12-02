/*
 * Реализация компилятора плагинов
 */

#include "plugin_compiler.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <array>
#include <sys/stat.h>

#ifdef _WIN32
    #include <direct.h>
    #define mkdir(path, mode) _mkdir(path)
#else
    #include <unistd.h>
#endif

bool PluginCompiler::ensure_directory_exists(const std::string& path) {
    struct stat info;
    
    if (stat(path.c_str(), &info) != 0) {
        // Директория не существует, создаем
#ifdef _WIN32
        return mkdir(path.c_str()) == 0;
#else
        return mkdir(path.c_str(), 0755) == 0;
#endif
    }
    
    return S_ISDIR(info.st_mode);
}

int PluginCompiler::execute_command(const std::string& command, std::string& output) {
    output = "";
    std::array<char, 128> buffer;
    
    FILE* pipe = popen((command + " 2>&1").c_str(), "r");
    if (!pipe) {
        output = "Failed to execute command";
        return -1;
    }
    
    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        output += buffer.data();
    }
    
    int return_code = pclose(pipe);
    return return_code;
}

bool PluginCompiler::compile_plugin(const std::string& source_code, 
                                   const std::string& output_path,
                                   std::string& error_output) {
    // Создаем необходимые директории
    ensure_directory_exists("compile_temp");
    ensure_directory_exists("plugins");
    
    // Путь к временному файлу с исходным кодом
    std::string temp_source = "compile_temp/plugin_temp.cpp";
    
    // Сохраняем исходный код во временный файл
    std::ofstream source_file(temp_source);
    if (!source_file.is_open()) {
        error_output = "Failed to create temporary source file: " + temp_source;
        return false;
    }
    
    source_file << source_code;
    source_file.close();
    
    // Формируем команду компиляции
    std::string compile_command;
    
#ifdef _WIN32
    // Windows: используем MinGW или MSVC
    compile_command = "g++ -std=c++17 -shared -fPIC -o \"" + output_path + "\" \"" + temp_source + "\"";
#elif __APPLE__
    // macOS: используем clang++
    compile_command = "clang++ -std=c++17 -shared -fPIC -undefined dynamic_lookup -o \"" + output_path + "\" \"" + temp_source + "\"";
#else
    // Linux: используем g++
    compile_command = "g++ -std=c++17 -shared -fPIC -o \"" + output_path + "\" \"" + temp_source + "\"";
#endif
    
    // Выполняем компиляцию
    int result = execute_command(compile_command, error_output);
    
    // Удаляем временный файл
    remove(temp_source.c_str());
    
    if (result != 0) {
        error_output = "Compilation failed:\n" + error_output;
        return false;
    }
    
    // Проверяем, что выходной файл создан
    struct stat info;
    if (stat(output_path.c_str(), &info) != 0) {
        error_output = "Output file was not created: " + output_path;
        return false;
    }
    
    error_output = "Compilation successful!";
    return true;
}
