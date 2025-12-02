#!/bin/bash
# Упрощенный скрипт для запуска сервера и клиентов (без expect)

GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m'

echo -e "${GREEN}=====================================${NC}"
echo -e "${GREEN}🚀 Запуск тестового окружения${NC}"
echo -e "${GREEN}=====================================${NC}"
echo ""

# Проверка компиляции
if [ ! -f "./chat_server" ]; then
    echo -e "${YELLOW}⚠️  Компилируем сервер...${NC}"
    make
    if [ $? -ne 0 ]; then
        echo -e "${RED}❌ Ошибка компиляции${NC}"
        exit 1
    fi
fi

# Функция очистки
cleanup() {
    echo ""
    echo -e "${YELLOW}🛑 Остановка процессов...${NC}"
    
    # Останавливаем сервер
    if [ ! -z "$SERVER_PID" ] && ps -p $SERVER_PID > /dev/null 2>&1; then
        kill $SERVER_PID 2>/dev/null
        echo -e "${GREEN}✅ Сервер остановлен${NC}"
    fi
    
    echo -e "${GREEN}✅ Завершено${NC}"
    exit 0
}

trap cleanup SIGINT SIGTERM

# Запуск сервера
echo -e "${BLUE}📡 Запуск сервера...${NC}"
./chat_server > server.log 2>&1 &
SERVER_PID=$!
sleep 2

if ! ps -p $SERVER_PID > /dev/null 2>&1; then
    echo -e "${RED}❌ Сервер не запустился${NC}"
    exit 1
fi

echo -e "${GREEN}✅ Сервер запущен (PID: $SERVER_PID)${NC}"
echo -e "${BLUE}🌐 Веб-интерфейс: http://localhost:8888${NC}"
echo ""

# Открываем 3 терминала с клиентами (macOS)
if [[ "$OSTYPE" == "darwin"* ]]; then
    echo -e "${BLUE}👤 Запуск клиентов в отдельных окнах...${NC}"
    
    osascript <<EOF
tell application "Terminal"
    do script "cd '$PWD' && echo 'Клиент 1' && python3 client.py"
    do script "cd '$PWD' && echo 'Клиент 2' && python3 client.py"
    do script "cd '$PWD' && echo 'Клиент 3' && python3 client.py"
end tell
EOF
    
    echo -e "${GREEN}✅ Клиенты запущены в отдельных терминалах${NC}"
else
    # Для Linux (требует xterm или gnome-terminal)
    echo -e "${BLUE}👤 Запуск клиентов...${NC}"
    
    if command -v gnome-terminal &> /dev/null; then
        gnome-terminal -- bash -c "cd '$PWD' && python3 client.py; exec bash"
        gnome-terminal -- bash -c "cd '$PWD' && python3 client.py; exec bash"
        gnome-terminal -- bash -c "cd '$PWD' && python3 client.py; exec bash"
    elif command -v xterm &> /dev/null; then
        xterm -e "cd '$PWD' && python3 client.py" &
        xterm -e "cd '$PWD' && python3 client.py" &
        xterm -e "cd '$PWD' && python3 client.py" &
    else
        echo -e "${RED}❌ Не найден эмулятор терминала${NC}"
        echo -e "${YELLOW}Запустите клиентов вручную: python3 client.py${NC}"
    fi
    
    echo -e "${GREEN}✅ Клиенты запущены${NC}"
fi

echo ""
echo -e "${GREEN}=====================================${NC}"
echo -e "${GREEN}✅ Окружение готово!${NC}"
echo -e "${GREEN}=====================================${NC}"
echo ""
echo -e "${YELLOW}Введите никнеймы в открывшихся окнах:${NC}"
echo -e "  - Client1"
echo -e "  - Client2"
echo -e "  - Client3"
echo ""
echo -e "${BLUE}Нажмите Ctrl+C для остановки${NC}"
echo ""

# Ожидание
wait $SERVER_PID
