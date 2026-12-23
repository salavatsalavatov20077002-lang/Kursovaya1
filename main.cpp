#include "clinic.h"
#include <iostream>
#include <memory>

using namespace clinic;

int main() {
    try {
        Database::instance().load();
        AuthService auth;
        bool running = true;

        while (running) {
            std::cout
                << "\n========================================\n"
                << " СИСТЕМА УЧЁТА ПАЦИЕНТОВ КЛИНИКИ\n"
                << "========================================\n"
                << "1. Войти в систему\n"
                << "0. Завершить программу\n";

            int choice = inputInt("Выбор: ");

            if (choice == 0) {
                running = false;
                break;
            }

            if (choice != 1) {
                std::cout << "Нет такого пункта.\n";
                continue;
            }

            try {
                std::string login = inputLine("Логин: ");
                std::string password = inputLine("Пароль: ");

                UserAccount user = auth.login(login, password);

                std::cout << "\nДобро пожаловать! Роль: "
                          << roleToString(user.role) << "\n";

                std::unique_ptr<RoleMenu> menu(
                    MenuFactory::create(user));

                menu->run();
            }
            catch (const std::exception& e) {
                std::cout << "Ошибка: " << e.what() << '\n';
            }
        }

        Database::instance().save();

        std::cout << "Данные сохранены. Работа завершена.\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: "
                  << e.what() << '\n';
        return 1;
    }

    return 0;
}