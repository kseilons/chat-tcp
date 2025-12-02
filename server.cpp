/*
 * Многопользовательский чат-сервер на C++
 * Поддерживает несколько клиентов одновременно
 * Кроссплатформенный: macOS, Linux, Windows
 */

#include "chat_server.h"
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <thread>
#include <mutex>
#include <memory>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <csignal>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    #define SOCKET_ERROR_CODE WSAECONNRESET
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <errno.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
    #define SOCKET_ERROR_CODE ECONNRESET
#endif

// Реализация ClientInfo
ChatServer::ClientInfo::ClientInfo(const std::string& nick, const std::string& addr, SOCKET sock)
    : nickname(nick), address(addr), socket(sock) {}

// Реализация ChatServer
ChatServer::ChatServer(const std::string& host, int port)
        : host(host), port(port), server_socket(INVALID_SOCKET), running(false) {
        
#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            throw std::runtime_error("Failed to initialize Winsock");
        }
#endif
    }
    
    ChatServer::~ChatServer() {
        shutdown_server();
#ifdef _WIN32
        WSACleanup();
#endif
    }
    
    void ChatServer::start_server() {
        server_socket = socket(AF_INET, SOCK_STREAM, 0);
        if (server_socket == INVALID_SOCKET) {
            throw std::runtime_error("Failed to create socket");
        }
        
        // Разрешаем повторное использование адреса
        int opt = 1;
        setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, 
                   reinterpret_cast<const char*>(&opt), sizeof(opt));
        
        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(port);
        
#ifdef _WIN32
        server_addr.sin_addr.s_addr = inet_addr(host.c_str());
#else
        if (host == "localhost" || host == "127.0.0.1") {
            server_addr.sin_addr.s_addr = INADDR_ANY;
        } else {
            inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr);
        }
#endif
        
        if (bind(server_socket, reinterpret_cast<sockaddr*>(&server_addr), 
                 sizeof(server_addr)) == SOCKET_ERROR) {
            throw std::runtime_error("Failed to bind socket");
        }
        
        if (listen(server_socket, 5) == SOCKET_ERROR) {
            throw std::runtime_error("Failed to listen on socket");
        }
        
        running = true;
        std::cout << "🚀 Чат-сервер запущен на " << host << ":" << port << std::endl;
        std::cout << "Ожидание подключений..." << std::endl;
        
        while (running) {
            sockaddr_in client_addr{};
            socklen_t client_len = sizeof(client_addr);
            
            SOCKET client_socket = accept(server_socket, 
                                        reinterpret_cast<sockaddr*>(&client_addr), 
                                        &client_len);
            
            if (client_socket == INVALID_SOCKET) {
                if (running) {
                    std::cerr << "❌ Ошибка accept" << std::endl;
                }
                continue;
            }
            
            std::string client_address = inet_ntoa(client_addr.sin_addr);
            client_address += ":" + std::to_string(ntohs(client_addr.sin_port));
            
            std::cout << "📱 Новое подключение: " << client_address << std::endl;
            
            // Создаем поток для обработки клиента
            std::thread client_thread(&ChatServer::handle_client, this, 
                                    client_socket, client_address);
            client_thread.detach();
        }
    }
    
    void ChatServer::handle_client(SOCKET client_socket, const std::string& client_address) {
        std::string nickname;
        
        try {
            // Получаем никнейм клиента
            char buffer[1024];
            int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
            
            if (bytes_received <= 0) {
                closesocket(client_socket);
                return;
            }
            
            buffer[bytes_received] = '\0';
            std::string nickname_request(buffer);
            
            if (nickname_request.substr(0, 5) == "NICK:") {
                nickname = nickname_request.substr(5);
                // Удаляем лишние пробелы
                nickname.erase(nickname.find_last_not_of(" \t\n\r") + 1);
                
                // Проверяем, не занят ли никнейм
                {
                    std::lock_guard<std::mutex> lock(clients_mutex);
                    for (const auto& client : clients) {
                        if (client->nickname == nickname) {
                            send(client_socket, "NICK_TAKEN", 10, 0);
                            closesocket(client_socket);
                            return;
                        }
                    }
                    
                    // Добавляем клиента в список
                    auto client_info = std::make_shared<ClientInfo>(nickname, client_address, client_socket);
                    clients.push_back(client_info);
                }
                
                send(client_socket, "NICK_OK", 7, 0);
                
                // Уведомляем всех о новом пользователе
                std::string join_message = "SYSTEM:🟢 " + nickname + " присоединился к чату";
                broadcast_message(join_message, client_socket);
                std::cout << "✅ " << nickname << " (" << client_address << ") присоединился к чату" << std::endl;
                
                // Небольшая задержка перед отправкой списка пользователей
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                
                // Отправляем обновленный список пользователей всем остальным клиентам (кроме нового)
                {
                    std::lock_guard<std::mutex> lock(clients_mutex);
                    std::string user_list = "USERS:";
                    
                    for (size_t i = 0; i < clients.size(); ++i) {
                        if (i > 0) user_list += ",";
                        user_list += clients[i]->nickname;
                    }
                    
                    // Отправляем всем клиентам кроме нового
                    std::vector<std::shared_ptr<ClientInfo>> disconnected_clients;
                    for (auto& client : clients) {
                        if (client->socket != client_socket) {
                            if (send(client->socket, user_list.c_str(), user_list.length(), 0) == SOCKET_ERROR) {
                                disconnected_clients.push_back(client);
                            }
                        }
                    }
                    
                    // Удаляем отключившихся клиентов
                    for (const auto& client : disconnected_clients) {
                        clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());
                        std::cout << "🔴 " << client->nickname << " отключился (потеряна связь)" << std::endl;
                    }
                }
            }
            
            // Обработка сообщений
            while (running) {
                bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
                
                if (bytes_received <= 0) {
                    break;
                }
                
                buffer[bytes_received] = '\0';
                std::string message(buffer);
                
                if (message.empty()) {
                    continue;
                }
                
                // Проверяем, является ли это команда плагина
                if (message[0] == '#' && plugin_manager.is_plugin_loaded()) {
                    std::string cmd_name = plugin_manager.get_command_name();
                    if (!cmd_name.empty()) {
                        // Убираем # из команды
                        std::string msg_cmd = message.substr(1);
                        size_t space_pos = msg_cmd.find(' ');
                        std::string cmd_only = (space_pos != std::string::npos) ? msg_cmd.substr(0, space_pos) : msg_cmd;
                        
                        if (cmd_only == cmd_name) {
                            // Команда плагина - обрабатываем через плагин
                            std::string response = plugin_manager.handle_command(msg_cmd, nickname);
                            if (!response.empty()) {
                                send(client_socket, response.c_str(), response.length(), 0);
                                continue;
                            }
                        }
                    }
                }
                
                // Проверяем команды клиента
                if (message == "#users") {
                    send_user_list(client_socket);
                    continue;
                }
                
                // Обработка команды переименования
                if (message.substr(0, 7) == "RENAME:") {
                    handle_rename(message.substr(7), nickname, client_socket);
                    continue;
                }
                
                // Проверяем, является ли это личным сообщением
                if (message.substr(0, 8) == "PRIVATE:") {
                    handle_private_message(message.substr(8), nickname, client_socket);
                    continue;
                }
                
                // Обработка сообщения через плагин (добавление/изменение тега)
                std::string processed_message = message;
                if (plugin_manager.is_plugin_loaded()) {
                    processed_message = plugin_manager.process_message(message, nickname);
                }
                
                // Создаем полное сообщение с временной меткой
                std::string timestamp = get_current_time();
                std::string full_message = "MSG:" + nickname + ":[" + timestamp + "] " + nickname + ": " + processed_message;
                
                std::cout << "💬 [" + timestamp + "] " + nickname + ": " + message << std::endl;
                broadcast_message(full_message, client_socket);
            }
            
        } catch (const std::exception& e) {
            std::cerr << "❌ Ошибка при обработке клиента " << nickname << ": " << e.what() << std::endl;
        }
        
        disconnect_client(client_socket, nickname);
    }
    
    void ChatServer::broadcast_message(const std::string& message, SOCKET exclude_socket) {
        std::lock_guard<std::mutex> lock(clients_mutex);
        std::vector<std::shared_ptr<ClientInfo>> disconnected_clients;
        
        for (auto& client : clients) {
            if (client->socket == exclude_socket) {
                continue;
            }
            
            if (send(client->socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
                disconnected_clients.push_back(client);
            }
        }
        
        // Удаляем отключившихся клиентов
        for (const auto& client : disconnected_clients) {
            clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());
            std::cout << "🔴 " << client->nickname << " отключился (потеряна связь)" << std::endl;
        }
    }
    
    void ChatServer::send_user_list(SOCKET client_socket) {
        std::lock_guard<std::mutex> lock(clients_mutex);
        std::string user_list = "USERS:";
        
        for (size_t i = 0; i < clients.size(); ++i) {
            if (i > 0) user_list += ",";
            user_list += clients[i]->nickname;
        }
        
        send(client_socket, user_list.c_str(), user_list.length(), 0);
    }
    
    void ChatServer::broadcast_user_list() {
        std::lock_guard<std::mutex> lock(clients_mutex);
        std::string user_list = "USERS:";
        
        for (size_t i = 0; i < clients.size(); ++i) {
            if (i > 0) user_list += ",";
            user_list += clients[i]->nickname;
        }
        
        // Отправляем всем клиентам
        std::vector<std::shared_ptr<ClientInfo>> disconnected_clients;
        for (auto& client : clients) {
            if (send(client->socket, user_list.c_str(), user_list.length(), 0) == SOCKET_ERROR) {
                disconnected_clients.push_back(client);
            }
        }
        
        // Удаляем отключившихся клиентов
        for (const auto& client : disconnected_clients) {
            clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());
            std::cout << "🔴 " << client->nickname << " отключился (потеряна связь)" << std::endl;
        }
    }
    
    void ChatServer::handle_private_message(const std::string& message_data, const std::string& sender, SOCKET sender_socket) {
        // Разбираем сообщение в формате "recipient:message"
        size_t colon_pos = message_data.find(':');
        if (colon_pos == std::string::npos) {
            std::string error_msg = "SYSTEM:❌ Неверный формат личного сообщения";
            send(sender_socket, error_msg.c_str(), error_msg.length(), 0);
            return;
        }
        
        std::string recipient = message_data.substr(0, colon_pos);
        std::string private_message = message_data.substr(colon_pos + 1);
        
        // Убираем лишние пробелы
        recipient.erase(recipient.find_last_not_of(" \t\n\r") + 1);
        private_message.erase(0, private_message.find_first_not_of(" \t\n\r"));
        
        if (recipient.empty() || private_message.empty()) {
            std::string error_msg = "SYSTEM:❌ Получатель или сообщение не могут быть пустыми";
            send(sender_socket, error_msg.c_str(), error_msg.length(), 0);
            return;
        }
        
        // Ищем получателя среди подключенных клиентов
        std::lock_guard<std::mutex> lock(clients_mutex);
        bool recipient_found = false;
        
        for (const auto& client : clients) {
            if (client->nickname == recipient) {
                recipient_found = true;
                
                // Создаем сообщение с временной меткой
                std::string timestamp = get_current_time();
                std::string full_private_message = "PRIVATE:[" + timestamp + "] " + sender + " → вам: " + private_message;
                
                // Отправляем личное сообщение получателю
                if (send(client->socket, full_private_message.c_str(), full_private_message.length(), 0) == SOCKET_ERROR) {
                    std::string error_msg = "SYSTEM:❌ Не удалось доставить сообщение пользователю " + recipient;
                    send(sender_socket, error_msg.c_str(), error_msg.length(), 0);
                } else {
                    // Логируем личное сообщение на сервере
                    std::cout << "🔒 [" + timestamp + "] " + sender + " → " + recipient + ": " + private_message << std::endl;
                }
                break;
            }
        }
        
        if (!recipient_found) {
            std::string error_msg = "SYSTEM:❌ Пользователь '" + recipient + "' не найден";
            send(sender_socket, error_msg.c_str(), error_msg.length(), 0);
        }
    }
    
    void ChatServer::handle_rename(const std::string& new_nickname_raw, std::string& current_nickname, SOCKET client_socket) {
        // Очищаем новый никнейм от лишних пробелов
        std::string new_nickname = new_nickname_raw;
        new_nickname.erase(0, new_nickname.find_first_not_of(" \t\n\r"));
        new_nickname.erase(new_nickname.find_last_not_of(" \t\n\r") + 1);
        
        // Проверяем валидность нового никнейма
        if (new_nickname.empty()) {
            std::string error_msg = "RENAME_ERROR:Никнейм не может быть пустым";
            send(client_socket, error_msg.c_str(), error_msg.length(), 0);
            return;
        }
        
        if (new_nickname.length() > 20) {
            std::string error_msg = "RENAME_ERROR:Никнейм слишком длинный (максимум 20 символов)";
            send(client_socket, error_msg.c_str(), error_msg.length(), 0);
            return;
        }
        
        if (new_nickname == current_nickname) {
            std::string error_msg = "RENAME_ERROR:Новый никнейм совпадает с текущим";
            send(client_socket, error_msg.c_str(), error_msg.length(), 0);
            return;
        }
        
        // Проверяем, не занят ли новый никнейм
        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            for (const auto& client : clients) {
                if (client->nickname == new_nickname) {
                    std::string error_msg = "RENAME_TAKEN:";
                    send(client_socket, error_msg.c_str(), error_msg.length(), 0);
                    return;
                }
            }
            
            // Обновляем никнейм в списке клиентов
            for (auto& client : clients) {
                if (client->socket == client_socket) {
                    client->nickname = new_nickname;
                    break;
                }
            }
        }
        
        // Уведомляем клиента об успешном переименовании
        std::string success_msg = "RENAME_OK:" + new_nickname;
        send(client_socket, success_msg.c_str(), success_msg.length(), 0);
        
        // Уведомляем всех остальных клиентов о смене никнейма
        std::string rename_announcement = "SYSTEM:📝 " + current_nickname + " изменил никнейм на " + new_nickname;
        broadcast_message(rename_announcement, client_socket);
        
        // Логируем переименование
        std::cout << "📝 " << current_nickname << " изменил никнейм на " << new_nickname << std::endl;
        
        // Обновляем локальную переменную с текущим никнеймом
        current_nickname = new_nickname;
        
        // Отправляем обновленный список пользователей всем клиентам
        broadcast_user_list();
    }
    
    void ChatServer::disconnect_client(SOCKET client_socket, const std::string& nickname) {
        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            clients.erase(
                std::remove_if(clients.begin(), clients.end(),
                    [client_socket](const std::shared_ptr<ClientInfo>& client) {
                        return client->socket == client_socket;
                    }),
                clients.end()
            );
        }
        
        closesocket(client_socket);
        
        if (!nickname.empty()) {
            std::string leave_message = "SYSTEM:🔴 " + nickname + " покинул чат";
            broadcast_message(leave_message, INVALID_SOCKET);
            std::cout << "👋 " << nickname << " отключился" << std::endl;
            
            // Отправляем обновленный список пользователей всем клиентам
            broadcast_user_list();
        }
    }
    
    void ChatServer::shutdown_server() {
        running = false;
        
        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            for (auto& client : clients) {
                closesocket(client->socket);
            }
            clients.clear();
        }
        
        if (server_socket != INVALID_SOCKET) {
            closesocket(server_socket);
            server_socket = INVALID_SOCKET;
        }
        
        std::cout << "✅ Сервер остановлен" << std::endl;
    }
    
    /**
     * Загрузить плагин
     * @param plugin_path - путь к .so файлу плагина
     * @return сообщение о результате загрузки
     */
    std::string ChatServer::load_plugin(const std::string& plugin_path) {
        std::string error_msg;
        
        // Уведомляем всех клиентов о загрузке плагина
        std::string notify_msg = "SYSTEM:🔄 Сервер загружает новый плагин, пожалуйста подождите...";
        broadcast_message(notify_msg, INVALID_SOCKET);
        
        if (plugin_manager.load_plugin(plugin_path, error_msg)) {
            std::string success_msg = "SYSTEM:✅ Плагин загружен успешно!";
            std::string cmd_name = plugin_manager.get_command_name();
            if (!cmd_name.empty()) {
                success_msg += " Доступна команда: #" + cmd_name;
            }
            broadcast_message(success_msg, INVALID_SOCKET);
            return "SUCCESS: " + success_msg;
        } else {
            std::string fail_msg = "SYSTEM:❌ Ошибка загрузки плагина: " + error_msg;
            broadcast_message(fail_msg, INVALID_SOCKET);
            return "ERROR: " + error_msg;
        }
    }
    
    /**
     * Выгрузить текущий плагин
     */
    std::string ChatServer::unload_plugin() {
        if (!plugin_manager.is_plugin_loaded()) {
            return "ERROR: Плагин не загружен";
        }
        
        std::string notify_msg = "SYSTEM:🔄 Плагин выгружен";
        broadcast_message(notify_msg, INVALID_SOCKET);
        
        plugin_manager.unload_plugin();
        return "SUCCESS: Плагин выгружен";
    }
    
    /**
     * Проверить, загружен ли плагин
     */
    bool ChatServer::is_plugin_loaded() const {
        return plugin_manager.is_plugin_loaded();
    }
    
    /**
     * Получить имя команды плагина
     */
    std::string ChatServer::get_plugin_command() const {
        return plugin_manager.get_command_name();
    }
    
std::string ChatServer::get_current_time() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    
    std::ostringstream oss;
    oss << std::put_time(&tm, "%H:%M:%S");
    return oss.str();
}
