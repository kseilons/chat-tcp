# AI Developer Guide - WebSocket Chat Server

Этот документ предназначен для нейросетей и AI-ассистентов, которые будут работать с кодом проекта.

## 1. Обзор проекта

**Описание:** Многопользовательский чат-сервер на C++ с поддержкой динамической загрузки плагинов через веб-интерфейс.

**Технологии:**
- C++17 (стандарт языка)
- POSIX sockets (сетевое взаимодействие)
- Dynamic library loading (`dlopen`/`dlsym`)
- Multi-threading (`std::thread`, `std::mutex`)
- HTTP (простой веб-сервер без библиотек)
- Python 3.x (клиент)

**Архитектура:**
- **Client-Server:** TCP сокеты, порт 12345
- **Multi-threaded:** Каждый клиент в отдельном потоке
- **Plugin System:** Динамическая загрузка `.so` библиотек в runtime
- **Web Interface:** HTTP сервер на порту 8888 для управления плагинами

**Компиляторы:** clang++ или g++ (macOS/Linux)

---

## 2. Структура файлов и директорий

```
web-socket-chat/
├── main.cpp                      # Точка входа, запуск серверов
├── server.cpp                    # Реализация ChatServer
├── chat_server.h                 # Интерфейс ChatServer
│
├── plugin_interface.h            # API для плагинов (extern "C")
├── plugin_manager.cpp/h          # Загрузка/выгрузка .so библиотек
├── plugin_compiler.cpp/h         # Компиляция C++ кода в .so
│
├── web_server.cpp/h              # HTTP сервер для управления
├── client.py                     # Тестовый клиент на Python
│
├── web/                          # Статические файлы веб-интерфейса
│   ├── index.html                # UI редактора плагинов
│   ├── style.css                 # Стили
│   └── script.js                 # Логика компиляции/загрузки
│
├── plugins/                      # Директория с плагинами
│   ├── example_plugin.cpp        # Пример: добавление тега [LOGGED]
│   ├── last_message_plugin.cpp   # Пример: хранение последних сообщений
│   └── current_plugin.so         # Текущий загруженный плагин
│
├── compile_temp/                 # Временные файлы компиляции
├── Makefile                      # Сборка проекта
└── README.md                     # Документация для пользователей
```

**Зависимости между компонентами:**
```
main.cpp
  ├─> ChatServer (server.cpp)
  │     ├─> PluginManager (plugin_manager.cpp)
  │     │     └─> PluginInterface (plugin_interface.h)
  │     └─> Socket API
  │
  └─> WebServer (web_server.cpp)
        ├─> PluginCompiler (plugin_compiler.cpp)
        └─> ChatServer (для управления плагинами)
```

---

## 3. Ключевые компоненты

### 3.1 ChatServer (`chat_server.h`, `server.cpp`)

**Назначение:** Основной TCP сервер для обработки чата.

**Основные методы:**
- `start_server()` - запуск сервера, accept соединений
- `handle_client(SOCKET, address)` - обработка клиента в отдельном потоке
- `broadcast_message(message, exclude_socket)` - рассылка всем клиентам
- `send_user_list(socket)` - отправка списка пользователей
- `handle_private_message(data, sender, socket)` - личные сообщения
- `disconnect_client(socket, nickname)` - отключение клиента

**Управление плагинами:**
- `load_plugin(path)` - загрузить плагин
- `unload_plugin()` - выгрузить плагин
- `is_plugin_loaded()` - проверка загрузки
- `get_plugin_command()` - получить имя команды плагина

**Важные поля:**
- `std::vector<ClientInfo> clients` - список подключенных клиентов
- `std::mutex clients_mutex` - защита доступа к clients
- `PluginManager plugin_manager` - менеджер плагинов
- `bool running` - флаг работы сервера

**Формат сообщений:**
- Обычное: `NICKNAME:MESSAGE` (рассылается всем)
- Системное: `SYSTEM:MESSAGE` (от сервера)
- Приватное: `@PRIVATE NICKNAME:SENDER:MESSAGE`
- Команда: `#COMMAND args` (обрабатывается плагином)

### 3.2 PluginManager (`plugin_manager.h`, `plugin_manager.cpp`)

**Назначение:** Загрузка/выгрузка `.so` библиотек, вызов функций плагинов.

**Основные методы:**
- `load_plugin(path, error_msg)` - загрузить плагин через `dlopen`
- `unload_plugin()` - выгрузить через `dlclose`
- `process_message(message, sender)` - вызов `process_message` плагина
- `handle_command(command, sender)` - вызов `handle_command` плагина

**Указатели на функции плагина:**
```cpp
void (*plugin_init_func)();
void (*plugin_cleanup_func)();
const char* (*get_command_name_func)();
const char* (*process_message_func)(const char*, const char*);
const char* (*handle_command_func)(const char*, const char*);
```

**Потокобезопасность:** Использует `std::mutex plugin_mutex` для защиты операций с плагином.

**Платформенные особенности:**
- macOS/Linux: `dlopen`, `dlsym`, `dlclose`
- Флаг: `RTLD_NOW | RTLD_LOCAL`

### 3.3 PluginCompiler (`plugin_compiler.h`, `plugin_compiler.cpp`)

**Назначение:** Компиляция C++ кода в `.so` библиотеку в runtime.

**Основные методы:**
- `compile_plugin(source_code, output_path, error_output)` - компиляция
- `execute_command(command, output)` - выполнение shell команды
- `ensure_directory_exists(path)` - создание директорий

**Процесс компиляции:**
1. Сохранить исходный код во временный `.cpp` файл
2. Выполнить команду компиляции:
   ```bash
   clang++ -std=c++17 -shared -fPIC -undefined dynamic_lookup \
           -o output.so source.cpp
   ```
3. Захватить stderr компилятора
4. Вернуть результат (успех/ошибки)

**Используемые директории:**
- `compile_temp/` - временные файлы

### 3.4 WebServer (`web_server.h`, `web_server.cpp`)

**Назначение:** HTTP сервер для управления плагинами через браузер.

**API Endpoints:**

| Метод | Путь | Описание |
|-------|------|----------|
| GET | `/` | Главная страница (index.html) |
| GET | `/style.css` | CSS стили |
| GET | `/script.js` | JavaScript |
| POST | `/compile-plugin` | Компиляция и загрузка плагина |
| POST | `/remove-plugin` | Удаление плагина |
| GET | `/plugin-status` | Статус загруженного плагина |

**Формат запросов/ответов:**

POST `/compile-plugin`:
```json
Request: { "source": "C++ код плагина" }
Response: { 
  "success": true/false, 
  "message": "описание",
  "command": "имя команды" (если успешно)
}
```

POST `/remove-plugin`:
```json
Response: { "success": true/false, "message": "описание" }
```

GET `/plugin-status`:
```json
Response: { 
  "loaded": true/false,
  "command": "имя команды" (если loaded=true)
}
```

**Основные методы:**
- `start()` - запуск сервера
- `stop()` - остановка
- `handle_request(socket)` - обработка HTTP запроса
- `send_response(socket, status, type, body)` - отправка ответа

### 3.5 Client (`client.py`)

**Назначение:** Простой консольный клиент для тестирования.

**Функции:**
- Подключение к серверу
- Ввод никнейма
- Отправка/получение сообщений
- Обработка команд

---

## 4. API плагинов

### 4.1 Обязательные функции

Все функции должны быть в блоке `extern "C"` для избежания name mangling.

```cpp
extern "C" {

// Инициализация плагина
void plugin_init();

// Очистка ресурсов
void plugin_cleanup();

// Обработка сообщения (обязательно!)
const char* process_message(const char* message, const char* sender);

}
```

### 4.2 Опциональные функции

```cpp
extern "C" {

// Имя команды (без #), возвращает nullptr если не нужна
const char* get_command_name();

// Обработчик команды, возвращает nullptr если не обработана
const char* handle_command(const char* command, const char* sender);

}
```

### 4.3 Управление памятью ⚠️

**КРИТИЧЕСКИ ВАЖНО:**
- Плагин **НЕ ДОЛЖЕН** возвращать указатели на локальные переменные
- Используйте **статический буфер** для строк:

```cpp
static std::string result_buffer;  // Статический!

const char* process_message(const char* message, const char* sender) {
    result_buffer = "[TAG] " + std::string(message);
    return result_buffer.c_str();  // Безопасно
}
```

**НЕ ДЕЛАЙТЕ ТАК:**
```cpp
const char* process_message(const char* message, const char* sender) {
    std::string result = "[TAG] " + std::string(message);
    return result.c_str();  // ❌ ОШИБКА! result уничтожится
}
```

### 4.4 Примеры плагинов

**Пример 1: Добавление тега**
```cpp
#include "../plugin_interface.h"
#include <string>

static std::string result_buffer;

extern "C" {

void plugin_init() {}
void plugin_cleanup() {}

const char* get_command_name() {
    return nullptr;  // Команда не нужна
}

const char* process_message(const char* message, const char* sender) {
    result_buffer = "[CUSTOM] ";
    result_buffer += message;
    return result_buffer.c_str();
}

const char* handle_command(const char* command, const char* sender) {
    return nullptr;  // Команды не обрабатываем
}

}
```

**Пример 2: Команда с состоянием**
```cpp
#include "../plugin_interface.h"
#include <string>
#include <map>

static std::map<std::string, int> message_count;
static std::string result_buffer;

extern "C" {

void plugin_init() {
    message_count.clear();
}

void plugin_cleanup() {
    message_count.clear();
}

const char* get_command_name() {
    return "count";  // Команда #count
}

const char* process_message(const char* message, const char* sender) {
    message_count[sender]++;
    return message;  // Без изменений
}

const char* handle_command(const char* command, const char* sender) {
    result_buffer = "SYSTEM:Вы отправили " + 
                    std::to_string(message_count[sender]) + 
                    " сообщений";
    return result_buffer.c_str();
}

}
```

---

## 5. Протоколы и форматы

### 5.1 Формат сообщений чата

**От клиента к серверу:**
```
MESSAGE\n           - обычное сообщение
#COMMAND args\n     - команда плагина
@list\n             - запрос списка пользователей
@private NICK MSG\n - личное сообщение
@rename NEWNICK\n   - смена никнейма
```

**От сервера к клиенту:**
```
NICKNAME:MESSAGE\n               - сообщение от пользователя
SYSTEM:MESSAGE\n                 - системное сообщение
@USERLIST Nick1,Nick2,Nick3\n    - список пользователей
@PRIVATE SENDER:MESSAGE\n        - личное сообщение
```

### 5.2 HTTP API

**Content-Type:** `application/json` для API, `text/html` для статики

**Коды ответов:**
- `200 OK` - успех
- `400 Bad Request` - ошибка запроса
- `404 Not Found` - файл не найден
- `500 Internal Server Error` - ошибка сервера

---

## 6. Правила разработки

### 6.1 Стандарты кодирования

**C++ Standard:** C++17
- Используйте `std::string`, `std::vector`, `std::map`
- Избегайте сырых указателей, используйте `std::shared_ptr`
- RAII для ресурсов (сокеты, файлы, библиотеки)

**Naming Conventions:**
- Классы: `PascalCase` (ChatServer, PluginManager)
- Методы/функции: `snake_case` (load_plugin, handle_client)
- Константы: `UPPER_CASE` (MAX_LOG_SIZE)
- Приватные поля: `snake_case` (clients, running)

**Комментарии:**
- Использовать `/* */` для заголовков файлов
- Использовать `//` для однострочных комментариев
- Документировать публичные методы

### 6.2 Управление памятью

**Сокеты:**
```cpp
// Всегда закрывать сокеты
close(client_socket);  // Linux/macOS
```

**Динамические библиотеки:**
```cpp
// Всегда вызывать dlclose
if (plugin_handle) {
    dlclose(plugin_handle);
    plugin_handle = nullptr;
}
```

**Плагины:**
```cpp
// Вызывать cleanup перед выгрузкой
if (plugin_cleanup_func) {
    plugin_cleanup_func();
}
```

### 6.3 Потокобезопасность

**Критические секции:**
- `clients` вектор - защищен `clients_mutex`
- Плагины - защищены `plugin_mutex`

**Паттерн использования:**
```cpp
{
    std::lock_guard<std::mutex> lock(clients_mutex);
    // Работа с clients
} // Автоматическая разблокировка
```

**НЕ ДЕЛАЙТЕ:**
```cpp
clients_mutex.lock();
// ... работа ...
// Забыли unlock() - deadlock!
```

### 6.4 Обработка ошибок

**Системные вызовы:**
```cpp
int result = socket(...);
if (result < 0) {
    std::cerr << "❌ Ошибка: " << strerror(errno) << std::endl;
    return;
}
```

**Динамическая загрузка:**
```cpp
void* handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
if (!handle) {
    error_msg = dlerror();
    return false;
}
```

**Сетевые операции:**
```cpp
ssize_t bytes = recv(socket, buffer, size, 0);
if (bytes <= 0) {
    // Клиент отключился или ошибка
    disconnect_client(socket, nickname);
    return;
}
```

---

## 7. Сборка и компиляция

### 7.1 Makefile targets

```bash
make               # Сборка сервера
make example_plugin # Сборка example_plugin.so
make clean         # Удаление .o и исполняемых файлов
make run           # Запуск сервера
make help          # Справка
```

### 7.2 Флаги компиляции

**Основной сервер:**
```makefile
CXX = clang++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -ldl -lpthread
```

**Плагины:**
```bash
clang++ -std=c++17 -shared -fPIC -undefined dynamic_lookup \
        -o plugin.so plugin.cpp
```

**Флаги:**
- `-std=c++17` - стандарт C++17
- `-shared` - создать shared library
- `-fPIC` - Position Independent Code
- `-undefined dynamic_lookup` - (macOS) отложенная привязка символов
- `-ldl` - библиотека динамической загрузки
- `-lpthread` - POSIX threads

### 7.3 Платформенные особенности

**macOS:**
- Используется `clang++`
- Флаг `-undefined dynamic_lookup` обязателен
- Расширение библиотек: `.so` (не `.dylib`)

**Linux:**
- Можно использовать `g++` или `clang++`
- Флаг `-rdynamic` может потребоваться
- Расширение библиотек: `.so`

**Windows:**
- Не поддерживается (требует MinGW и адаптации кода)

---

## 8. Типичные задачи

### 8.1 Добавить новый плагин

1. Создать файл `plugins/my_plugin.cpp`
2. Включить `#include "../plugin_interface.h"`
3. Реализовать обязательные функции в `extern "C"`
4. Создать статический буфер для строк
5. Скомпилировать:
   ```bash
   clang++ -std=c++17 -shared -fPIC -undefined dynamic_lookup \
           -o plugins/my_plugin.so plugins/my_plugin.cpp
   ```
6. Загрузить через веб-интерфейс или вручную

### 8.2 Изменить протокол сообщений

1. Обновить `handle_client()` в `server.cpp`
2. Обновить парсинг сообщений
3. Обновить `broadcast_message()` если нужно
4. Обновить `client.py` для поддержки нового формата

### 8.3 Добавить новую команду

**В плагине:**
```cpp
const char* get_command_name() {
    return "mycommand";  // #mycommand
}

const char* handle_command(const char* command, const char* sender) {
    // Обработка команды
    result_buffer = "SYSTEM:Ответ на команду";
    return result_buffer.c_str();
}
```

**В сервере:** Команды автоматически обрабатываются через `PluginManager`.

### 8.4 Добавить новый HTTP endpoint

1. В `web_server.cpp`, метод `handle_request()`:
   ```cpp
   if (path == "/my-endpoint") {
       std::string result = handle_my_endpoint(body);
       send_response(client_socket, 200, "application/json", result);
       return;
   }
   ```
2. Добавить метод `handle_my_endpoint()`
3. Обновить `script.js` для вызова endpoint

---

## 9. Важные технические детали

### 9.1 Работа с .so библиотеками

**Загрузка:**
```cpp
void* handle = dlopen("path/to/plugin.so", RTLD_NOW | RTLD_LOCAL);
if (!handle) {
    std::cerr << dlerror() << std::endl;
}
```

**Получение функции:**
```cpp
typedef void (*InitFunc)();
InitFunc init = (InitFunc)dlsym(handle, "plugin_init");
if (!init) {
    std::cerr << "Символ не найден: " << dlerror() << std::endl;
}
```

**Выгрузка:**
```cpp
dlclose(handle);
handle = nullptr;
```

### 9.2 extern "C" и name mangling

**Проблема:** C++ изменяет имена функций (name mangling) для поддержки перегрузки.

**Решение:** `extern "C"` отключает name mangling:
```cpp
extern "C" {
    void plugin_init();  // Имя останется "plugin_init"
}
```

**Без extern "C":**
```cpp
void plugin_init();  // Имя станет "_Z11plugin_initv" или похожее
```

### 9.3 Статические буферы для строк

**Почему статические:**
- Функции возвращают `const char*`
- Локальные переменные уничтожаются при выходе из функции
- Статические переменные живут до конца программы

**Правильно:**
```cpp
static std::string buffer;

const char* get_string() {
    buffer = "Hello";
    return buffer.c_str();  // ✅ Безопасно
}
```

**Неправильно:**
```cpp
const char* get_string() {
    std::string buffer = "Hello";
    return buffer.c_str();  // ❌ Dangling pointer!
}
```

### 9.4 Многопоточность

**Потоки в проекте:**
1. Главный поток - `start_server()`, accept соединений
2. Поток веб-сервера - `WebServer::start()`
3. Потоки клиентов - по одному на каждого клиента

**Синхронизация:**
- `clients_mutex` - защита вектора clients
- `plugin_mutex` - защита операций с плагином

**Важно:**
- Всегда захватывать мутекс перед доступом к общим данным
- Использовать `std::lock_guard` для автоматической разблокировки
- Избегать захвата нескольких мутексов (риск deadlock)

### 9.5 Особенности сокетов

**Блокирующие операции:**
- `accept()` - блокируется до нового соединения
- `recv()` - блокируется до получения данных
- `send()` - может блокироваться если буфер полон

**Определение отключения:**
```cpp
ssize_t bytes = recv(socket, buffer, size, 0);
if (bytes == 0) {
    // Клиент закрыл соединение
} else if (bytes < 0) {
    // Ошибка сети
}
```

**Закрытие сокета:**
```cpp
close(socket);  // Linux/macOS
```

---

## 10. Не делать (антипаттерны)

### 10.1 Частые ошибки

❌ **Забыть `extern "C"` в плагинах**
```cpp
void plugin_init() {}  // Не найдется через dlsym!
```
✅ **Правильно:**
```cpp
extern "C" {
    void plugin_init() {}
}
```

---

❌ **Возврат локальных переменных**
```cpp
const char* get_message() {
    std::string msg = "Hello";
    return msg.c_str();  // Dangling pointer!
}
```
✅ **Правильно:**
```cpp
static std::string msg;
const char* get_message() {
    msg = "Hello";
    return msg.c_str();
}
```

---

❌ **Забыть закрыть сокет**
```cpp
void handle_client(SOCKET socket) {
    // ... работа ...
    return;  // Утечка файлового дескриптора!
}
```
✅ **Правильно:**
```cpp
void handle_client(SOCKET socket) {
    // ... работа ...
    close(socket);
}
```

---

❌ **Доступ к clients без мутекса**
```cpp
void broadcast(const std::string& msg) {
    for (auto& client : clients) {  // Race condition!
        send(client->socket, ...);
    }
}
```
✅ **Правильно:**
```cpp
void broadcast(const std::string& msg) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (auto& client : clients) {
        send(client->socket, ...);
    }
}
```

---

❌ **Не вызывать plugin_cleanup**
```cpp
void unload_plugin() {
    dlclose(plugin_handle);  // Утечка ресурсов плагина!
}
```
✅ **Правильно:**
```cpp
void unload_plugin() {
    if (plugin_cleanup_func) {
        plugin_cleanup_func();  // Очистка
    }
    dlclose(plugin_handle);
}
```

### 10.2 Проблемы с памятью

❌ **Утечка памяти в плагине**
```cpp
const char* process_message(const char* msg, const char* sender) {
    char* result = new char[1024];  // Утечка!
    strcpy(result, msg);
    return result;
}
```
✅ **Правильно:**
```cpp
static std::string result;
const char* process_message(const char* msg, const char* sender) {
    result = msg;
    return result.c_str();
}
```

### 10.3 Проблемы с потоками

❌ **Deadlock**
```cpp
void func1() {
    std::lock_guard<std::mutex> lock1(mutex_a);
    std::lock_guard<std::mutex> lock2(mutex_b);
}

void func2() {
    std::lock_guard<std::mutex> lock1(mutex_b);  // Обратный порядок!
    std::lock_guard<std::mutex> lock2(mutex_a);  // Deadlock!
}
```
✅ **Правильно:** Всегда захватывать мутексы в одном порядке

---

❌ **Забыть join() потока**
```cpp
std::thread client_thread(handle_client, socket, address);
// Забыли вызвать join() или detach()
```
✅ **Правильно:**
```cpp
std::thread client_thread(handle_client, socket, address);
client_thread.detach();  // Или join() если нужно ждать
```

---

## 11. Быстрый старт для AI

### Если нужно написать плагин:

1. Скопировать шаблон из `plugins/example_plugin.cpp`
2. Изменить логику `process_message` и `handle_command`
3. Убедиться в использовании `static std::string` для буферов
4. Проверить наличие `extern "C"`
5. Компилировать с флагами: `-std=c++17 -shared -fPIC -undefined dynamic_lookup`

### Если нужно изменить сервер:

1. Изучить `chat_server.h` для публичного API
2. Найти соответствующий метод в `server.cpp`
3. Проверить использование мутексов для общих данных
4. Тестировать с несколькими клиентами
5. Проверить корректное закрытие ресурсов

### Если нужно добавить API endpoint:

1. Добавить обработчик в `WebServer::handle_request()`
2. Создать метод `handle_XXX()`
3. Обновить `script.js` для вызова
4. Использовать JSON для запросов/ответов

---

## 12. Полезные команды

```bash
# Сборка проекта
make

# Сборка плагина вручную
clang++ -std=c++17 -shared -fPIC -undefined dynamic_lookup \
        -o plugins/my_plugin.so plugins/my_plugin.cpp

# Запуск сервера
./chat_server

# Запуск клиента
python3 client.py

# Проверка символов в .so
nm -g plugins/example_plugin.so | grep plugin

# Очистка
make clean

# Проверка ошибок компиляции
clang++ -std=c++17 -Wall -Wextra -c server.cpp
```

---

## 13. Контрольный список перед изменением кода

- [ ] Понял ли я структуру проекта?
- [ ] Определил ли я, какие компоненты нужно изменить?
- [ ] Проверил ли я использование мутексов?
- [ ] Закрываю ли я все ресурсы (сокеты, библиотеки)?
- [ ] Использую ли я статические буферы для строк в плагинах?
- [ ] Применил ли я `extern "C"` в плагинах?
- [ ] Проверил ли я обработку ошибок?
- [ ] Протестировал ли я с несколькими клиентами?

---

**Версия документа:** 1.0  
**Последнее обновление:** 3 декабря 2025 г.
