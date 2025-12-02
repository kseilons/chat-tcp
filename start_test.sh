#!/bin/bash
# Скрипт для запуска сервера и 3 клиентов для тестирования

# Цвета для вывода
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}=====================================${NC}"
echo -e "${GREEN}🚀 Запуск тестового окружения${NC}"
echo -e "${GREEN}=====================================${NC}"
echo ""

# Проверяем наличие исполняемого файла сервера
if [ ! -f "./chat_server" ]; then
    echo -e "${YELLOW}⚠️  Сервер не скомпилирован. Компилируем...${NC}"
    make
    if [ $? -ne 0 ]; then
        echo -e "${RED}❌ Ошибка компиляции${NC}"
        exit 1
    fi
fi

# Проверяем наличие клиента
if [ ! -f "./client.py" ]; then
    echo -e "${RED}❌ Файл client.py не найден${NC}"
    exit 1
fi

# Функция для очистки процессов при выходе
cleanup() {
    echo ""
    echo -e "${YELLOW}🛑 Остановка всех процессов...${NC}"
    
    # Останавливаем сервер
    if [ ! -z "$SERVER_PID" ]; then
        kill $SERVER_PID 2>/dev/null
        echo -e "${GREEN}✅ Сервер остановлен${NC}"
    fi
    
    # Останавливаем клиентов
    for pid in "${CLIENT_PIDS[@]}"; do
        kill $pid 2>/dev/null
    done
    echo -e "${GREEN}✅ Клиенты остановлены${NC}"
    
    exit 0
}

# Устанавливаем обработчик сигналов
trap cleanup SIGINT SIGTERM

# Запускаем сервер в фоне
echo -e "${BLUE}📡 Запуск сервера...${NC}"
./chat_server > server.log 2>&1 &
SERVER_PID=$!

# Ждем запуска сервера
sleep 2

# Проверяем, что сервер запущен
if ! ps -p $SERVER_PID > /dev/null; then
    echo -e "${RED}❌ Не удалось запустить сервер${NC}"
    echo -e "${YELLOW}Логи сервера:${NC}"
    cat server.log
    exit 1
fi

echo -e "${GREEN}✅ Сервер запущен (PID: $SERVER_PID)${NC}"
echo -e "${BLUE}🌐 Веб-интерфейс: http://localhost:8888${NC}"
echo ""

# Массив для хранения PID клиентов
declare -a CLIENT_PIDS

# Функция для автоматического ввода в клиент
start_client() {
    local nickname=$1
    local client_num=$2
    
    echo -e "${BLUE}👤 Запуск клиента $client_num: $nickname${NC}"
    
    # Создаем expect-скрипт для автоматического ввода
    expect <<EOF > /dev/null 2>&1 &
spawn python3 client.py
expect "localhost):"
send "\r"
expect "12345):"
send "\r"
expect "никнейм:"
send "$nickname\r"
interact
EOF
    
    CLIENT_PIDS+=($!)
    sleep 1
}

# Запускаем 3 клиента
start_client "Client1" 1
start_client "Client2" 2
start_client "Client3" 3

echo ""
echo -e "${GREEN}=====================================${NC}"
echo -e "${GREEN}✅ Тестовое окружение запущено!${NC}"
echo -e "${GREEN}=====================================${NC}"
echo ""
echo -e "${YELLOW}Информация:${NC}"
echo -e "  🖥️  Сервер PID: ${SERVER_PID}"
echo -e "  👥 Клиенты: 3 (${CLIENT_PIDS[@]})"
echo -e "  🌐 Веб: http://localhost:8888"
echo -e "  📝 Логи сервера: server.log"
echo ""
echo -e "${BLUE}Нажмите Ctrl+C для остановки${NC}"
echo ""

# Ожидаем завершения (будет работать пока не нажмут Ctrl+C)
wait
