/*
 * Заголовочный файл чат-сервера
 */

#ifndef CHAT_SERVER_H
#define CHAT_SERVER_H

#include <string>
#include <vector>
#include <map>
#include <thread>
#include <mutex>
#include <memory>
#include "plugin_manager.h"

#ifdef _WIN32
    #include <winsock2.h>
    #define SOCKET int
#else
    #define SOCKET int
#endif

class ChatServer {
private:
    struct ClientInfo {
        std::string nickname;
        std::string address;
        SOCKET socket;
        
        ClientInfo(const std::string& nick, const std::string& addr, SOCKET sock);
    };
    
    std::string host;
    int port;
    SOCKET server_socket;
    std::vector<std::shared_ptr<ClientInfo>> clients;
    std::mutex clients_mutex;
    bool running;
    PluginManager plugin_manager;
    
    void handle_client(SOCKET client_socket, const std::string& client_address);
    void broadcast_message(const std::string& message, SOCKET exclude_socket);
    void send_user_list(SOCKET client_socket);
    void broadcast_user_list();
    void handle_private_message(const std::string& message_data, const std::string& sender, SOCKET sender_socket);
    void handle_rename(const std::string& new_nickname_raw, std::string& current_nickname, SOCKET client_socket);
    void disconnect_client(SOCKET client_socket, const std::string& nickname);
    std::string get_current_time();
    
public:
    ChatServer(const std::string& host, int port);
    ~ChatServer();
    
    void start_server();
    void shutdown_server();
    
    // Методы для работы с плагинами
    std::string load_plugin(const std::string& plugin_path);
    std::string unload_plugin();
    bool is_plugin_loaded() const;
    std::string get_plugin_command() const;
};

#endif // CHAT_SERVER_H
