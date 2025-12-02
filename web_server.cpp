/*
 * Реализация веб-сервера
 */

#include "web_server.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #define closesocket close
#endif

WebServer::WebServer(int port, ChatServer* chat_server)
    : port(port), server_socket(-1), running(false), chat_server(chat_server) {
}

WebServer::~WebServer() {
    stop();
}

void WebServer::start() {
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        std::cerr << "❌ Не удалось создать сокет веб-сервера" << std::endl;
        return;
    }
    
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, 
               reinterpret_cast<const char*>(&opt), sizeof(opt));
    
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(server_socket, reinterpret_cast<sockaddr*>(&server_addr), 
             sizeof(server_addr)) < 0) {
        std::cerr << "❌ Не удалось привязать веб-сервер к порту " << port << std::endl;
        closesocket(server_socket);
        return;
    }
    
    if (listen(server_socket, 5) < 0) {
        std::cerr << "❌ Не удалось запустить прослушивание веб-сервера" << std::endl;
        closesocket(server_socket);
        return;
    }
    
    running = true;
    std::cout << "🌐 Веб-интерфейс запущен на http://localhost:" << port << std::endl;
    
    while (running) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        
        int client_socket = accept(server_socket, 
                                   reinterpret_cast<sockaddr*>(&client_addr), 
                                   &client_len);
        
        if (client_socket < 0) {
            if (running) {
                std::cerr << "❌ Ошибка accept в веб-сервере" << std::endl;
            }
            continue;
        }
        
        handle_request(client_socket);
        closesocket(client_socket);
    }
}

void WebServer::stop() {
    running = false;
    if (server_socket >= 0) {
        closesocket(server_socket);
        server_socket = -1;
    }
}

bool WebServer::parse_request(const std::string& request, std::string& method, 
                             std::string& path, std::string& body) {
    std::istringstream stream(request);
    std::string line;
    
    // Первая строка: метод, путь, версия
    if (!std::getline(stream, line)) return false;
    
    std::istringstream first_line(line);
    std::string version;
    first_line >> method >> path >> version;
    
    // Ищем тело запроса (после пустой строки)
    bool found_empty = false;
    while (std::getline(stream, line)) {
        if (line == "\r" || line.empty()) {
            found_empty = true;
            break;
        }
    }
    
    if (found_empty) {
        std::ostringstream body_stream;
        while (std::getline(stream, line)) {
            body_stream << line << "\n";
        }
        body = body_stream.str();
    }
    
    return true;
}

void WebServer::send_response(int client_socket, int status_code, 
                             const std::string& content_type, 
                             const std::string& body) {
    std::string status_text = (status_code == 200) ? "OK" : "Not Found";
    
    std::ostringstream response;
    response << "HTTP/1.1 " << status_code << " " << status_text << "\r\n";
    response << "Content-Type: " << content_type << "\r\n";
    response << "Content-Length: " << body.length() << "\r\n";
    response << "Connection: close\r\n";
    response << "\r\n";
    response << body;
    
    std::string response_str = response.str();
    send(client_socket, response_str.c_str(), response_str.length(), 0);
}

std::string WebServer::load_static_file(const std::string& path) {
    std::string file_path = "web" + path;
    std::ifstream file(file_path);
    
    if (!file.is_open()) {
        return "";
    }
    
    std::ostringstream content;
    content << file.rdbuf();
    return content.str();
}

std::string WebServer::handle_compile_plugin(const std::string& source_code) {
    std::string output_path = "plugins/current_plugin.so";
    std::string error_output;
    
    bool success = PluginCompiler::compile_plugin(source_code, output_path, error_output);
    
    if (success) {
        // Загружаем плагин в чат-сервер
        std::string load_result = chat_server->load_plugin(output_path);
        
        return "{\"success\": true, \"message\": \"" + error_output + "\", \"loadResult\": \"" + load_result + "\"}";
    } else {
        // Экранируем спецсимволы для JSON
        std::string escaped_error;
        for (char c : error_output) {
            if (c == '"') escaped_error += "\\\"";
            else if (c == '\n') escaped_error += "\\n";
            else if (c == '\r') escaped_error += "\\r";
            else if (c == '\\') escaped_error += "\\\\";
            else escaped_error += c;
        }
        
        return "{\"success\": false, \"message\": \"" + escaped_error + "\"}";
    }
}

std::string WebServer::handle_remove_plugin() {
    std::string result = chat_server->unload_plugin();
    
    if (result.find("SUCCESS") != std::string::npos) {
        return "{\"success\": true, \"message\": \"Плагин выгружен\"}";
    } else {
        return "{\"success\": false, \"message\": \"" + result + "\"}";
    }
}

std::string WebServer::handle_plugin_status() {
    bool loaded = chat_server->is_plugin_loaded();
    std::string command = chat_server->get_plugin_command();
    
    if (loaded) {
        return "{\"loaded\": true, \"command\": \"" + command + "\"}";
    } else {
        return "{\"loaded\": false}";
    }
}

void WebServer::handle_request(int client_socket) {
    char buffer[8192];
    int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    
    if (bytes_received <= 0) {
        return;
    }
    
    buffer[bytes_received] = '\0';
    std::string request(buffer);
    
    std::string method, path, body;
    if (!parse_request(request, method, path, body)) {
        send_response(client_socket, 400, "text/plain", "Bad Request");
        return;
    }
    
    std::cout << "🌐 " << method << " " << path << std::endl;
    
    // Маршрутизация
    if (method == "GET" && path == "/") {
        std::string content = load_static_file("/index.html");
        if (!content.empty()) {
            send_response(client_socket, 200, "text/html", content);
        } else {
            send_response(client_socket, 404, "text/plain", "Not Found");
        }
    }
    else if (method == "GET" && path == "/style.css") {
        std::string content = load_static_file("/style.css");
        if (!content.empty()) {
            send_response(client_socket, 200, "text/css", content);
        } else {
            send_response(client_socket, 404, "text/plain", "Not Found");
        }
    }
    else if (method == "GET" && path == "/script.js") {
        std::string content = load_static_file("/script.js");
        if (!content.empty()) {
            send_response(client_socket, 200, "application/javascript", content);
        } else {
            send_response(client_socket, 404, "text/plain", "Not Found");
        }
    }
    else if (method == "POST" && path == "/compile-plugin") {
        std::string response = handle_compile_plugin(body);
        send_response(client_socket, 200, "application/json", response);
    }
    else if (method == "POST" && path == "/remove-plugin") {
        std::string response = handle_remove_plugin();
        send_response(client_socket, 200, "application/json", response);
    }
    else if (method == "GET" && path == "/plugin-status") {
        std::string response = handle_plugin_status();
        send_response(client_socket, 200, "application/json", response);
    }
    else {
        send_response(client_socket, 404, "text/plain", "Not Found");
    }
}
