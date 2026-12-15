#include "MainMenu.h"
#include "include/Logger.h"

#include <exception>
#include <iostream>

int main() {
    try {
        MainMenu menu;
        menu.run();
        return 0;
    } catch (const std::exception& error) {
        Logger::exception("Критическая ошибка приложения", error);
        std::cerr << "Критическая ошибка. Подробности записаны в data/theater.log.\n";
        return 1;
    } catch (...) {
        Logger::error("Критическая ошибка приложения: неизвестное исключение.");
        std::cerr << "Критическая ошибка. Подробности записаны в data/theater.log.\n";
        return 1;
    }
}
