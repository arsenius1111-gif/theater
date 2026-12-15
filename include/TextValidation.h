#ifndef THEATER_TEXT_VALIDATION_H
#define THEATER_TEXT_VALIDATION_H

#include <cstddef>
#include <string_view>

namespace TextValidation {

[[nodiscard]] inline bool isForbiddenCodePoint(unsigned int codePoint) noexcept {
    return codePoint <= 0x1FU ||
        (codePoint >= 0x7FU && codePoint <= 0x9FU) ||
        codePoint == 0x00ADU ||
        (codePoint >= 0x200BU && codePoint <= 0x200FU) ||
        (codePoint >= 0x202AU && codePoint <= 0x202EU) ||
        codePoint == 0x2028U || codePoint == 0x2029U ||
        (codePoint >= 0x2060U && codePoint <= 0x206FU) ||
        codePoint == 0xFEFFU || codePoint == 0xFFFDU ||
        (codePoint >= 0xFDD0U && codePoint <= 0xFDEFU) ||
        (codePoint & 0xFFFFU) == 0xFFFEU ||
        (codePoint & 0xFFFFU) == 0xFFFFU;
}

[[nodiscard]] inline bool decodeCodePoint(
    std::string_view value,
    std::size_t& index,
    unsigned int& codePoint
) noexcept {
    if (index >= value.size()) {
        return false;
    }

    const std::byte firstByte = static_cast<std::byte>(
        static_cast<unsigned char>(value[index])
    );
    const unsigned int first = std::to_integer<unsigned int>(firstByte);
    std::size_t sequenceLength = 0;

    if (first <= 0x7FU) {
        codePoint = first;
        sequenceLength = 1;
    } else if (first >= 0xC2U && first <= 0xDFU) {
        codePoint = std::to_integer<unsigned int>(firstByte & std::byte{0x1F});
        sequenceLength = 2;
    } else if (first >= 0xE0U && first <= 0xEFU) {
        codePoint = std::to_integer<unsigned int>(firstByte & std::byte{0x0F});
        sequenceLength = 3;
    } else if (first >= 0xF0U && first <= 0xF4U) {
        codePoint = std::to_integer<unsigned int>(firstByte & std::byte{0x07});
        sequenceLength = 4;
    } else {
        return false;
    }

    if (index + sequenceLength > value.size()) {
        return false;
    }

    constexpr std::byte continuationMask{0xC0};
    constexpr std::byte continuationPrefix{0x80};
    constexpr std::byte payloadMask{0x3F};

    for (std::size_t offset = 1; offset < sequenceLength; ++offset) {
        const std::byte nextByte = static_cast<std::byte>(
            static_cast<unsigned char>(value[index + offset])
        );
        const unsigned int next = std::to_integer<unsigned int>(nextByte);

        if ((nextByte & continuationMask) != continuationPrefix) {
            return false;
        }

        if (offset == 1 &&
            ((first == 0xE0U && next < 0xA0U) ||
             (first == 0xEDU && next > 0x9FU) ||
             (first == 0xF0U && next < 0x90U) ||
             (first == 0xF4U && next > 0x8FU))) {
            return false;
        }

        codePoint = (codePoint << 6U) |
            std::to_integer<unsigned int>(nextByte & payloadMask);
    }

    index += sequenceLength;
    return !isForbiddenCodePoint(codePoint);
}

[[nodiscard]] inline bool isValidUtf8(std::string_view value) noexcept {
    std::size_t index = 0;
    while (index < value.size()) {
        unsigned int codePoint = 0;
        if (!decodeCodePoint(value, index, codePoint)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] inline bool isUnicodeWhitespace(unsigned int codePoint) noexcept {
    return codePoint == 0x20U || codePoint == 0x00A0U ||
        codePoint == 0x1680U ||
        (codePoint >= 0x2000U && codePoint <= 0x200AU) ||
        codePoint == 0x202FU || codePoint == 0x205FU ||
        codePoint == 0x3000U;
}

[[nodiscard]] inline bool isLetter(unsigned int codePoint) noexcept {
    return (codePoint >= 0x0041U && codePoint <= 0x005AU) ||
        (codePoint >= 0x0061U && codePoint <= 0x007AU) ||
        (codePoint >= 0x00C0U && codePoint <= 0x02AFU &&
            codePoint != 0x00D7U && codePoint != 0x00F7U) ||
        (codePoint >= 0x0370U && codePoint <= 0x03FFU) ||
        (codePoint >= 0x0400U && codePoint <= 0x052FU) ||
        (codePoint >= 0x0531U && codePoint <= 0x0588U) ||
        (codePoint >= 0x05D0U && codePoint <= 0x05EAU) ||
        (codePoint >= 0x0620U && codePoint <= 0x064AU) ||
        (codePoint >= 0x066EU && codePoint <= 0x06D3U) ||
        (codePoint >= 0x0710U && codePoint <= 0x074AU) ||
        (codePoint >= 0x0904U && codePoint <= 0x0939U) ||
        (codePoint >= 0x0E01U && codePoint <= 0x0E2EU) ||
        (codePoint >= 0x1E00U && codePoint <= 0x1EFFU) ||
        (codePoint >= 0x3041U && codePoint <= 0x3096U) ||
        (codePoint >= 0x30A1U && codePoint <= 0x30FAU) ||
        (codePoint >= 0x3400U && codePoint <= 0x4DBFU) ||
        (codePoint >= 0x4E00U && codePoint <= 0x9FFFU) ||
        (codePoint >= 0xAC00U && codePoint <= 0xD7A3U);
}

[[nodiscard]] inline bool isCombiningMark(unsigned int codePoint) noexcept {
    return (codePoint >= 0x0300U && codePoint <= 0x036FU) ||
        (codePoint >= 0x0483U && codePoint <= 0x0489U) ||
        (codePoint >= 0x1AB0U && codePoint <= 0x1AFFU) ||
        (codePoint >= 0x1DC0U && codePoint <= 0x1DFFU) ||
        (codePoint >= 0x20D0U && codePoint <= 0x20FFU) ||
        (codePoint >= 0xFE20U && codePoint <= 0xFE2FU);
}

// Единые правила для пользовательского ввода и текста из файлов.
// Разрешены буквы, цифры и обычная пунктуация; запрещены пустые строки,
// некорректный UTF-8 и управляющие/невидимые символы.
[[nodiscard]] inline bool isValidText(
    std::string_view value,
    std::size_t maxLength = 120
) noexcept {
    if (value.empty() || value.size() > maxLength || !isValidUtf8(value)) {
        return false;
    }

    std::size_t index = 0;
    bool hasVisibleCharacter = false;

    while (index < value.size()) {
        unsigned int codePoint = 0;
        if (!decodeCodePoint(value, index, codePoint)) {
            return false;
        }

        if (!isUnicodeWhitespace(codePoint)) {
            hasVisibleCharacter = true;
        }
    }

    return hasVisibleCharacter;
}

[[nodiscard]] inline bool isValidPersonName(std::string_view value) noexcept {
    if (value.empty() || value.size() > 100 || !isValidUtf8(value)) {
        return false;
    }

    std::size_t index = 0;
    bool hasLetter = false;
    bool previousWasLetter = false;

    while (index < value.size()) {
        unsigned int codePoint = 0;
        if (!decodeCodePoint(value, index, codePoint)) {
            return false;
        }

        if (isLetter(codePoint)) {
            hasLetter = true;
            previousWasLetter = true;
        } else if (isUnicodeWhitespace(codePoint) ||
                   codePoint == 0x2DU || codePoint == 0x27U ||
                   codePoint == 0x2EU || codePoint == 0x2019U) {
            previousWasLetter = false;
        } else if (isCombiningMark(codePoint) && previousWasLetter) {
            // Диакритический знак допустим только после буквы.
        } else {
            return false;
        }
    }

    return hasLetter;
}

} // namespace TextValidation

#endif
