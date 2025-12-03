#!/usr/bin/env python3
"""
Клиент для многопользовательского чата
Совместим с macOS и Windows
"""

import socket
import threading
import os
import sys
from datetime import datetime


class ChatClient:
    def __init__(self):
        self.client_socket = None
        self.nickname = None
        self.connected = False
        self.users_online = []
        self.favorite_user = None  # Пользователь-фаворит
        self._requesting_users = False  # Флаг запроса списка пользователей
        self._pending_favorite = None  # Пользователь для установки как фаворит после обновления списка

    # ANSI цветовые коды
    @staticmethod
    def green_text(text):
        """Зеленый цвет для сообщений фаворита"""
        return f"\033[92m{text}\033[0m"

    @staticmethod
    def yellow_text(text):
        """Желтый цвет для системных сообщений"""
        return f"\033[93m{text}\033[0m"

    def connect_to_server(self, host="localhost", port=12345):
        """Подключение к серверу"""
        try:
            self.client_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.client_socket.connect((host, port))
            return True
        except Exception as e:
            print(f"❌ Ошибка подключения к серверу: {e}")
            return False

    def register_nickname(self, nickname):
        """Регистрация никнейма на сервере"""
        try:
            self.client_socket.send(f"NICK:{nickname}".encode("utf-8"))
            response = self.client_socket.recv(1024).decode("utf-8")

            if response == "NICK_OK":
                self.nickname = nickname
                self.connected = True
                return True
            elif response == "NICK_TAKEN":
                print(f"❌ Никнейм '{nickname}' уже занят. Попробуйте другой.")
                return False
            else:
                print(f"❌ Неожиданный ответ сервера: {response}")
                return False

        except Exception as e:
            print(f"❌ Ошибка при регистрации никнейма: {e}")
            return False

    def listen_for_messages(self):
        """Прослушивание сообщений от сервера"""
        while self.connected:
            try:
                message = self.client_socket.recv(1024).decode("utf-8")
                if not message:
                    break

                # Обработка специальных сообщений
                if message.startswith("USERS:"):
                    self.update_user_list(message[6:])
                    # Если это ответ на команду #users, показываем список
                    if hasattr(self, '_requesting_users') and self._requesting_users:
                        self.show_users()
                        self._requesting_users = False
                    continue
                elif message.startswith("MSG:"):
                    # Обработка обычных сообщений с информацией об отправителе
                    self.display_user_message(message[4:])
                    continue
                elif message.startswith("PRIVATE:"):
                    # Личное сообщение
                    private_msg = message[8:]
                    print(f"\r{' ' * 50}\r🔒 {private_msg}")
                    print(f"[{self.nickname}] ", end="", flush=True)
                    continue
                elif message.startswith("SYSTEM:"):
                    # Системные сообщения (присоединение/отключение)
                    system_msg = message[7:]
                    print(f"\r{' ' * 50}\r{self.yellow_text(system_msg)}")
                    print(f"[{self.nickname}] ", end="", flush=True)
                    continue
                elif message.startswith("RENAME_OK:"):
                    # Успешное переименование
                    new_nickname = message[10:]
                    old_nickname = self.nickname
                    self.nickname = new_nickname
                    print(f"\r{' ' * 50}\r✅ Ваш никнейм изменен с '{old_nickname}' на '{new_nickname}'")
                    print(f"[{self.nickname}] ", end="", flush=True)
                    continue
                elif message.startswith("RENAME_TAKEN:"):
                    # Никнейм уже занят
                    print(f"\r{' ' * 50}\r❌ Никнейм уже занят. Попробуйте другой.")
                    print(f"[{self.nickname}] ", end="", flush=True)
                    continue
                elif message.startswith("RENAME_ERROR:"):
                    # Ошибка переименования
                    error_msg = message[13:]
                    print(f"\r{' ' * 50}\r❌ Ошибка переименования: {error_msg}")
                    print(f"[{self.nickname}] ", end="", flush=True)
                    continue

                # Обычное сообщение (для совместимости со старыми версиями)
                print(f"\r{' ' * 50}\r{message}")
                print(f"[{self.nickname}] ", end="", flush=True)

            except Exception as e:
                if self.connected:
                    print(f"\n❌ Ошибка при получении сообщения: {e}")
                break

        self.connected = False

    def display_user_message(self, message_data):
        """Отображение сообщения пользователя с проверкой на фаворита"""
        # Разбираем сообщение: отправитель:[время] отправитель: текст
        if ":" in message_data:
            sender, rest = message_data.split(":", 1)

            # Проверяем, является ли отправитель фаворитом
            if self.favorite_user and sender == self.favorite_user:
                colored_message = self.green_text(rest)
            else:
                colored_message = rest

            print(f"\r{' ' * 50}\r{colored_message}")
        else:
            print(f"\r{' ' * 50}\r{message_data}")

        print(f"[{self.nickname}] ", end="", flush=True)

    def update_user_list(self, users_str):
        """Обновление списка пользователей онлайн"""
        if users_str:
            self.users_online = users_str.split(",")
        else:
            self.users_online = []

        # Проверяем, что фаворит еще онлайн
        if self.favorite_user and self.favorite_user not in self.users_online:
            print(f"\n💔 Ваш фаворит '{self.favorite_user}' покинул чат")
            self.favorite_user = None

        # Проверяем, есть ли ожидающий установки фаворит
        if self._pending_favorite:
            username = self._pending_favorite
            self._pending_favorite = None
            
            if username == self.nickname:
                print("❌ Вы не можете установить себя как фаворита")
                return
                
            if username in self.users_online:
                self.favorite_user = username
                print(f"⭐ Пользователь '{username}' установлен как фаворит")
                print("💡 Сообщения от этого пользователя будут отображаться другим цветом")
            else:
                print(f"❌ Пользователь '{username}' не найден в чате")

    def send_message(self, message):
        """Отправка сообщения на сервер"""
        try:
            if message and self.connected:
                self.client_socket.send(message.encode("utf-8"))
                return True
        except Exception as e:
            print(f"❌ Ошибка при отправке сообщения: {e}")
            self.connected = False
        return False

    def show_commands(self):
        """Показать доступные команды"""
        print("\n=== 📋 Доступные команды ===")
        print("#help - показать эту справку")
        print("#users - показать пользователей онлайн")
        print("#favorite <никнейм> - установить пользователя как фаворита")
        print("#unfavorite - убрать фаворита")
        print("#showfavorite - показать текущего фаворита")
        print("#rename <новый_никнейм> - изменить свой никнейм")
        print("#lengths - включить/выключить замену слов на их длины (плагин)")
        print("@<никнейм> <сообщение> - отправить личное сообщение")
        print("#clear - очистить экран")
        print("#quit или #exit - выйти из чата")
        print("=============================\n")

    def show_users(self):
        """Показать пользователей онлайн"""
        if self.users_online:
            print(f"\n👥 Пользователи онлайн ({len(self.users_online)}):")
            for i, user in enumerate(self.users_online, 1):
                status = " (вы)" if user == self.nickname else ""
                favorite_mark = " ⭐" if user == self.favorite_user else ""
                print(f"  {i}. {user}{status}{favorite_mark}")
        else:
            print("\n👥 Нет пользователей онлайн")
        print()

    def set_favorite(self, username):
        """Установить пользователя как фаворита"""
        if username == self.nickname:
            print("❌ Вы не можете установить себя как фаворита")
            return

        if username not in self.users_online:
            # Попробуем обновить список пользователей и проверить еще раз
            print("🔄 Обновляем список пользователей...")
            self._requesting_users = False  # Не показываем список
            self.send_message("#users")
            
            # Сохраняем имя пользователя для повторной попытки после обновления списка
            self._pending_favorite = username
            print(f"⏳ Ожидаем обновления списка пользователей для установки '{username}' как фаворита...")
            return

        self.favorite_user = username
        print(f"⭐ Пользователь '{username}' установлен как фаворит")
        print("💡 Сообщения от этого пользователя будут отображаться другим цветом")

    def unset_favorite(self):
        """Убрать фаворита"""
        if self.favorite_user:
            old_favorite = self.favorite_user
            self.favorite_user = None
            print(f"🔄 Пользователь '{old_favorite}' больше не является фаворитом")
        else:
            print("ℹ️  У вас нет установленного фаворита")

    def show_favorite(self):
        """Показать текущего фаворита"""
        if self.favorite_user:
            print(f"⭐ Текущий фаворит: {self.favorite_user}")
        else:
            print("ℹ️  У вас нет установленного фаворита")

    def rename_user(self, new_nickname):
        """Изменить никнейм пользователя"""
        if not new_nickname:
            print("❌ Новый никнейм не может быть пустым")
            return
            
        if len(new_nickname) > 20:
            print("❌ Никнейм слишком длинный (максимум 20 символов)")
            return
            
        if new_nickname == self.nickname:
            print("❌ Новый никнейм совпадает с текущим")
            return
            
        # Отправляем команду переименования на сервер
        rename_command = f"RENAME:{new_nickname}"
        if self.send_message(rename_command):
            print(f"⏳ Отправлен запрос на изменение никнейма на '{new_nickname}'...")
        else:
            print("❌ Ошибка отправки запроса на переименование")

    def handle_private_message(self, message):
        """Обработка личного сообщения в формате @username message"""
        # Убираем @ в начале
        message = message[1:]
        
        # Разделяем на получателя и сообщение
        parts = message.split(" ", 1)
        if len(parts) < 2:
            print("❌ Неверный формат. Используйте: @никнейм сообщение")
            return
            
        recipient = parts[0].strip()
        private_message = parts[1].strip()
        
        if not recipient:
            print("❌ Укажите получателя сообщения")
            return
            
        if not private_message:
            print("❌ Сообщение не может быть пустым")
            return
            
        if recipient == self.nickname:
            print("❌ Вы не можете отправить сообщение самому себе")
            return
        
        # Отправляем команду личного сообщения на сервер
        # Сервер сам проверит, существует ли получатель
        command = f"PRIVATE:{recipient}:{private_message}"
        if self.send_message(command):
            print(f"🔒 ➤ {recipient}: {private_message}")
        else:
            print("❌ Ошибка отправки личного сообщения")

    def clear_screen(self):
        """Очистка экрана"""
        os.system("cls" if os.name == "nt" else "clear")

    def disconnect(self):
        """Отключение от сервера"""
        self.connected = False
        if self.client_socket:
            try:
                self.client_socket.close()
            except Exception:
                pass
        print("👋 Отключено от сервера")

    def start_chat(self):
        """Основной цикл чата"""
        print("=== 💬 Многопользовательский чат ===")

        # Получение данных для подключения
        while True:
            host = input("🌐 Введите адрес сервера (Enter для localhost): ").strip()
            if not host:
                host = "localhost"

            try:
                port = input("🔌 Введите порт (Enter для 12345): ").strip()
                port = int(port) if port else 12345
                break
            except ValueError:
                print("❌ Неверный формат порта. Попробуйте еще раз.")

        # Подключение к серверу
        print(f"🔗 Подключение к {host}:{port}...")
        if not self.connect_to_server(host, port):
            return

        print("✅ Подключено к серверу!")

        # Регистрация никнейма
        while True:
            nickname = input("👤 Введите ваш никнейм: ").strip()
            if not nickname:
                print("❌ Никнейм не может быть пустым")
                continue
            if len(nickname) > 20:
                print("❌ Никнейм слишком длинный (максимум 20 символов)")
                continue

            if self.register_nickname(nickname):
                break

        print(f"✅ Добро пожаловать в чат, {self.nickname}!")
        print("💡 Введите #help для просмотра команд")

        # Запуск потока прослушивания сообщений
        listen_thread = threading.Thread(target=self.listen_for_messages)
        listen_thread.daemon = True
        listen_thread.start()

        # Запрашиваем список пользователей при подключении
        self.send_message("#users")

        # Основной цикл ввода сообщений
        try:
            while self.connected:
                message = input(f"[{self.nickname}] ").strip()

                if not message:
                    continue

                # Обработка команд
                if message.startswith("#"):
                    parts = message.split(" ", 1)
                    command = parts[0].lower()
                    args = parts[1] if len(parts) > 1 else ""

                    if command in ["#quit", "#exit"]:
                        break
                    elif command == "#help":
                        self.show_commands()
                    elif command == "#users":
                        # Отправляем запрос на сервер для получения актуального списка пользователей
                        self._requesting_users = True
                        if not self.send_message("#users"):
                            break
                    elif command == "#clear":
                        self.clear_screen()
                    elif command == "#favorite":
                        if args:
                            self.set_favorite(args.strip())
                        else:
                            print(
                                "❌ Укажите никнейм пользователя. Пример: #favorite НикнеймПользователя"
                            )
                    elif command == "#unfavorite":
                        self.unset_favorite()
                    elif command == "#showfavorite":
                        self.show_favorite()
                    elif command == "#rename":
                        if args:
                            self.rename_user(args.strip())
                        else:
                            print(
                                "❌ Укажите новый никнейм. Пример: #rename НовыйНикнейм"
                            )
                    else:
                        # Неизвестная команда - отправляем на сервер (возможно это команда плагина)
                        if not self.send_message(message):
                            break
                elif message.startswith("@"):
                    # Обработка личного сообщения
                    self.handle_private_message(message)
                else:
                    # Отправка обычного сообщения
                    if not self.send_message(message):
                        break

        except KeyboardInterrupt:
            print("\n🛑 Выход по Ctrl+C...")
        except EOFError:
            print("\n🛑 Выход...")
        finally:
            self.disconnect()


def main():
    client = ChatClient()
    client.start_chat()


if __name__ == "__main__":
    main()
