
#include "Hall.h"

#include "../Exceptions/InvalidDataException.h"
#include "../Exceptions/CapacityExceededException.h"
#include "../Exceptions/NotFoundException.h"
#include "../Exceptions/InvalidOperationException.h"
#include "../include/DomainRules.h"

#include <format>
#include <iostream>
#include <string>
#include <utility>

Hall::Hall(int number_, int capacity_)
: number(number_), capacity(capacity_) {

    if (number_ <= 0) {
        throw InvalidDataException(
            "Номер зала должен быть положительным.");
    }

    if (capacity_ <= 0) {
        throw InvalidDataException(
            "Вместимость зала должна быть положительной.");
    }
}

int Hall::getNumber() const {
    return number;
}

int Hall::getCapacity() const {
    return capacity;
}

int Hall::getTicketsSold() const {
    return ticketsSold;
}

void Hall::restoreTicketsSold(int sold) {
    if (sold < 0 || sold > capacity) {
        throw InvalidDataException(
            "Количество проданных билетов в файле выходит за допустимые пределы.");
    }

    ticketsSold = sold;
}

void Hall::setCapacity(int newCapacity) {
    if (newCapacity <= 0) {
        throw InvalidDataException(
            "Вместимость должна быть положительной.");
    }

    if (newCapacity < ticketsSold) {
        throw InvalidOperationException(
            "Нельзя установить вместимость меньше "
            "количества проданных билетов.");
    }

    capacity = newCapacity;
    std::cout << "Вместимость зала изменена.\n";
}

bool Hall::sellTickets(int count) {
    if (count <= 0) {
        throw InvalidDataException(
            "Количество билетов должно быть положительным.");
    }

    if (count > capacity - ticketsSold) {
        throw CapacityExceededException(
            "Нельзя продать столько билетов: "
            "превышена вместимость зала.");
    }

    ticketsSold += count;

    std::cout << "Билеты успешно проданы.\n";
    return true;
}

bool Hall::addPerformance(std::shared_ptr<Performance> p) {
    if (!p) {
        throw InvalidDataException(
            "Нельзя добавить пустой спектакль.");
    }

    *this += std::move(p);
    return true;
}

const Collection<std::shared_ptr<Performance>>&
Hall::getPerformances() const {
    return performances;
}

Collection<std::shared_ptr<Performance>>&
Hall::getPerformances() {
    return performances;
}

void Hall::displayFullInfo() const {
    std::cout << "\nЗал №" << number << '\n';
    std::cout << "Вместимость: " << capacity << '\n';
    std::cout << "Продано билетов: " << ticketsSold << '\n';
    std::cout << "Свободных мест: "
              << capacity - ticketsSold << '\n';
    std::cout << "Репертуар:\n";

    if (performances.empty()) {
        std::cout << "Репертуар пуст.\n";
        return;
    }

    for (std::size_t i = 0; i < performances.size(); ++i) {
        std::cout << "\n" << i + 1 << ".\n";

        if (performances[i]) {
            performances[i]->displayInfo();
        }
    }
}

Hall& Hall::operator+=(std::shared_ptr<Performance> p) {
    if (!p) {
        throw InvalidDataException(
            "Нельзя добавить пустой спектакль.");
    }

    int totalDuration = 0;

    for (const auto& performance : performances) {
        if (performance) {
            if (!DomainRules::canAddRepertoireDuration(
                    totalDuration,
                    performance->getDuration())) {
                throw InvalidOperationException(
                    "Текущий репертуар зала уже нарушает ограничение по длительности.");
            }
            totalDuration += performance->getDuration();
        }
    }

    if (!DomainRules::canAddRepertoireDuration(
            totalDuration,
            p->getDuration())) {
        throw InvalidOperationException(
            std::format(
                "Нельзя добавить спектакль: общая длительность репертуара превысит {} минут.",
                DomainRules::maxRepertoireMinutes
            )
        );
    }

    performances.add(std::move(p));

    std::cout << "Спектакль добавлен в репертуар.\n";
    return *this;
}

Hall& Hall::operator-=(const Performance& p) {
    const auto index = findByPredicate(
        performances,
        [&p](const std::shared_ptr<Performance>& performance) {
            return performance && *performance == p;
        });

    if (!index.has_value()) {
        throw NotFoundException(
            "Такого спектакля нет в репертуаре.");
    }

    performances.removeAt(*index);

    std::cout << "Спектакль удалён из репертуара.\n";
    return *this;
}

void printHallAnalytics(const Hall& hall) {
    double occupancy = 0.0;

    if (hall.capacity > 0) {
        occupancy = static_cast<double>(hall.ticketsSold)
            / hall.capacity * 100.0;
    }

    int totalDuration = 0;

    for (const auto& performance : hall.performances) {
        if (performance) {
            totalDuration += performance->getDuration();
        }
    }

    std::cout << "\nАналитика зала №" << hall.number << '\n';
    std::cout << "Продано билетов: " << hall.ticketsSold
              << " из " << hall.capacity << '\n';
    std::cout << "Заполняемость: " << occupancy << "%\n";
    std::cout << "Количество спектаклей: "
              << hall.performances.size() << '\n';
    std::cout << "Общая длительность репертуара: "
              << totalDuration << " мин.\n";
}
