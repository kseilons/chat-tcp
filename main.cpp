/*
 * Главный файл - запуск чат-сервера и веб-интерфейса
 */

#include "chat_server.h"
#include "web_server.h"
#include <thread>
#include <csignal>
#include <iostream>

// Глобальные переменные для обработки сигналов
ChatServer* global_server = nullptr;
WebServer* global_web_server = nullptr;

void signal_handler(int signal) {
    std::cout << "\n🛑 Получен сигнал остановки..." << std::endl;
    
    if (global_web_server) {
        global_web_server->stop();
    }
    
    if (global_server) {
        global_server->shutdown_server();
    }
    
    exit(0);
}

int main() {
    std::cout << "=====================================" << std::endl;
    std::cout << "💬 Многопользовательский чат-сервер" << std::endl;
    std::cout << "🔌 С поддержкой динамических плагинов" << std::endl;
    std::cout << "=====================================" << std::endl;
    std::cout << "\nДля остановки нажмите Ctrl+C\n" << std::endl;
    
    // Устанавливаем обработчики сигналов
    signal(SIGINT, signal_handler);
#ifndef _WIN32
    signal(SIGTERM, signal_handler);
#endif
    
    try {
        // Создаем чат-сервер
        ChatServer server("localhost", 12345);
        global_server = &server;
        
        // Создаем веб-сервер
        WebServer web_server(8888, &server);
        global_web_server = &web_server;
        
        // Запускаем веб-сервер в отдельном потоке
        std::thread web_thread([&web_server]() {
            web_server.start();
        });
        
        // Запускаем чат-сервер в основном потоке
        server.start_server();
        
        // Ждем завершения веб-сервера
        web_thread.join();
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Критическая ошибка: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
