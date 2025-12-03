# Dockerfile для сборки и запуска чат-сервера с поддержкой плагинов

# Используем Ubuntu как базовый образ
FROM ubuntu:22.04

# Устанавливаем переменные окружения для избежания интерактивных запросов
ENV DEBIAN_FRONTEND=noninteractive

# Устанавливаем необходимые пакеты
# build-essential включает g++, make и необходимые библиотеки
# clang устанавливаем для использования clang++ как указано в Makefile
RUN apt-get update && apt-get install -y \
    build-essential \
    clang \
    make \
    libc6-dev \
    && rm -rf /var/lib/apt/lists/*

# Создаем рабочую директорию
WORKDIR /app

# Копируем исходный код проекта
COPY Makefile ./
COPY *.cpp ./
COPY *.h ./
COPY plugins/ ./plugins/
COPY web/ ./web/

# Создаем необходимые директории
RUN mkdir -p plugins compile_temp

# Собираем проект
RUN make clean || true
RUN make

# Открываем порты для чат-сервера и веб-интерфейса
EXPOSE 12345 8888

# Запускаем сервер
CMD ["./chat_server"]

