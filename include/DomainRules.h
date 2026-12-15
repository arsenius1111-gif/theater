#ifndef THEATER_DOMAIN_RULES_H
#define THEATER_DOMAIN_RULES_H

#include <cstddef>

namespace DomainRules {

inline constexpr int maxRepertoireMinutes = 480;
inline constexpr std::size_t maxRecords = 10000;
inline constexpr std::size_t maxTotalRepertoireLinks = 100000;

// Проверяет добавление длительности без риска переполнения int.
[[nodiscard]] inline bool canAddRepertoireDuration(
    int currentDuration,
    int additionalDuration
) noexcept {
    return currentDuration >= 0 &&
        currentDuration <= maxRepertoireMinutes &&
        additionalDuration > 0 &&
        additionalDuration <= maxRepertoireMinutes - currentDuration;
}

} // namespace DomainRules

#endif
