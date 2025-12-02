/*
 * Реализация менеджера плагинов
 */

#include "plugin_manager.h"
#include "plugin_interface.h"
#include <iostream>

#ifdef _WIN32
    #include <windows.h>
    #define LOAD_LIBRARY(path) LoadLibraryA(path)
    #define GET_FUNCTION(handle, name) GetProcAddress((HMODULE)handle, name)
    #define CLOSE_LIBRARY(handle) FreeLibrary((HMODULE)handle)
    #define LIBRARY_ERROR() GetLastError()
#else
    #include <dlfcn.h>
    #define LOAD_LIBRARY(path) dlopen(path, RTLD_LAZY)
    #define GET_FUNCTION(handle, name) dlsym(handle, name)
    #define CLOSE_LIBRARY(handle) dlclose(handle)
    #define LIBRARY_ERROR() dlerror()
#endif

PluginManager::PluginManager() 
    : plugin_handle(nullptr),
      plugin_init_func(nullptr),
      plugin_cleanup_func(nullptr),
      get_command_name_func(nullptr),
      process_message_func(nullptr),
      handle_command_func(nullptr) {
}

PluginManager::~PluginManager() {
    unload_plugin();
}

bool PluginManager::load_plugin(const std::string& path, std::string& error_msg) {
    std::lock_guard<std::mutex> lock(plugin_mutex);
    
    // Выгружаем текущий плагин, если есть
    if (plugin_handle) {
        if (plugin_cleanup_func) {
            plugin_cleanup_func();
        }
        CLOSE_LIBRARY(plugin_handle);
        plugin_handle = nullptr;
    }
    
    // Загружаем новую библиотеку
    plugin_handle = LOAD_LIBRARY(path.c_str());
    if (!plugin_handle) {
#ifdef _WIN32
        error_msg = "Failed to load library. Error code: " + std::to_string(LIBRARY_ERROR());
#else
        const char* err = (const char*)LIBRARY_ERROR();
        error_msg = err ? err : "Unknown error loading library";
#endif
        return false;
    }
    
    // Загружаем обязательные функции
    plugin_init_func = (void(*)())GET_FUNCTION(plugin_handle, "plugin_init");
    plugin_cleanup_func = (void(*)())GET_FUNCTION(plugin_handle, "plugin_cleanup");
    process_message_func = (const char*(*)(const char*, const char*))GET_FUNCTION(plugin_handle, "process_message");
    
    if (!plugin_init_func || !plugin_cleanup_func || !process_message_func) {
        error_msg = "Plugin missing required functions (plugin_init, plugin_cleanup, process_message)";
        CLOSE_LIBRARY(plugin_handle);
        plugin_handle = nullptr;
        return false;
    }
    
    // Загружаем опциональные функции
    get_command_name_func = (const char*(*)())GET_FUNCTION(plugin_handle, "get_command_name");
    handle_command_func = (const char*(*)(const char*, const char*))GET_FUNCTION(plugin_handle, "handle_command");
    
    // Инициализируем плагин
    plugin_init_func();
    
    // Кэшируем имя команды
    if (get_command_name_func) {
        const char* cmd = get_command_name_func();
        command_name = cmd ? cmd : "";
    } else {
        command_name = "";
    }
    
    std::cout << "✅ Плагин загружен: " << path << std::endl;
    if (!command_name.empty()) {
        std::cout << "   Команда: #" << command_name << std::endl;
    }
    
    return true;
}

void PluginManager::unload_plugin() {
    std::lock_guard<std::mutex> lock(plugin_mutex);
    
    if (plugin_handle) {
        if (plugin_cleanup_func) {
            plugin_cleanup_func();
        }
        CLOSE_LIBRARY(plugin_handle);
        plugin_handle = nullptr;
        plugin_init_func = nullptr;
        plugin_cleanup_func = nullptr;
        get_command_name_func = nullptr;
        process_message_func = nullptr;
        handle_command_func = nullptr;
        command_name = "";
        
        std::cout << "✅ Плагин выгружен" << std::endl;
    }
}

bool PluginManager::is_plugin_loaded() const {
    return plugin_handle != nullptr;
}

std::string PluginManager::get_command_name() const {
    return command_name;
}

std::string PluginManager::process_message(const std::string& message, const std::string& sender) {
    std::lock_guard<std::mutex> lock(plugin_mutex);
    
    if (!plugin_handle || !process_message_func) {
        return message;  // Возвращаем оригинальное сообщение
    }
    
    const char* result = process_message_func(message.c_str(), sender.c_str());
    return result ? result : message;
}

std::string PluginManager::handle_command(const std::string& command, const std::string& sender) {
    std::lock_guard<std::mutex> lock(plugin_mutex);
    
    if (!plugin_handle || !handle_command_func) {
        return "";  // Команда не обработана
    }
    
    const char* result = handle_command_func(command.c_str(), sender.c_str());
    return result ? result : "";
}
