# Makefile для чат-сервера с поддержкой плагинов

CXX = clang++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -ldl -lpthread

# Определяем платформу
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    # macOS
    LDFLAGS += -undefined dynamic_lookup
endif

# Основные файлы
TARGET = chat_server
SOURCES = main.cpp server.cpp plugin_manager.cpp plugin_compiler.cpp web_server.cpp
OBJECTS = $(SOURCES:.cpp=.o)

# Директории
PLUGIN_DIR = plugins
WEB_DIR = web
COMPILE_TEMP = compile_temp

# Основная цель
all: dirs $(TARGET)

# Создание директорий
dirs:
	@mkdir -p $(PLUGIN_DIR)
	@mkdir -p $(WEB_DIR)
	@mkdir -p $(COMPILE_TEMP)

# Сборка основного сервера
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✅ Сервер скомпилирован: ./$(TARGET)"

# Компиляция объектных файлов
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Компиляция примера плагина
example_plugin: $(PLUGIN_DIR)/example_plugin.cpp
	$(CXX) -std=c++17 -shared -fPIC -undefined dynamic_lookup -o $(PLUGIN_DIR)/example_plugin.so $(PLUGIN_DIR)/example_plugin.cpp
	@echo "✅ Пример плагина скомпилирован: $(PLUGIN_DIR)/example_plugin.so"

# Очистка
clean:
	rm -f $(TARGET) $(OBJECTS)
	rm -f $(PLUGIN_DIR)/*.so
	rm -rf $(COMPILE_TEMP)/*
	@echo "✅ Очистка завершена"

# Полная очистка
distclean: clean
	rm -rf $(PLUGIN_DIR)
	rm -rf $(COMPILE_TEMP)
	@echo "✅ Полная очистка завершена"

# Запуск сервера
run: $(TARGET)
	./$(TARGET)

# Справка
help:
	@echo "Доступные команды:"
	@echo "  make                - Собрать сервер"
	@echo "  make example_plugin - Собрать пример плагина"
	@echo "  make clean          - Очистить скомпилированные файлы"
	@echo "  make run            - Запустить сервер"
	@echo "  make help           - Показать эту справку"

.PHONY: all clean distclean run help dirs example_plugin
