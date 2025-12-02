/*
 * Веб-сервер для управления плагинами
 * Простой HTTP-сервер на чистом C++
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <string>
#include <functional>
#include "plugin_compiler.h"
#include "chat_server.h"

class WebServer {
private:
    int port;
    int server_socket;
    bool running;
    ChatServer* chat_server;  // Указатель на чат-сервер для управления
    
    /**
     * Обработка HTTP-запроса
     */
    void handle_request(int client_socket);
    
    /**
     * Парсинг HTTP-запроса
     */
    bool parse_request(const std::string& request, std::string& method, 
                      std::string& path, std::string& body);
    
    /**
     * Отправка HTTP-ответа
     */
    void send_response(int client_socket, int status_code, 
                      const std::string& content_type, 
                      const std::string& body);
    
    /**
     * Обработка POST /compile-plugin
     */
    std::string handle_compile_plugin(const std::string& source_code);
    
    /**
     * Обработка POST /remove-plugin
     */
    std::string handle_remove_plugin();
    
    /**
     * Обработка GET /plugin-status
     */
    std::string handle_plugin_status();
    
    /**
     * Загрузка статического файла
     */
    std::string load_static_file(const std::string& path);
    
public:
    WebServer(int port, ChatServer* chat_server);
    ~WebServer();
    
    /**
     * Запустить веб-сервер
     */
    void start();
    
    /**
     * Остановить веб-сервер
     */
    void stop();
};

#endif // WEB_SERVER_H
