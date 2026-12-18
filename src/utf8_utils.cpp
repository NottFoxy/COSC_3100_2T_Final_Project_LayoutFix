#include "utf8_utils.hpp"

namespace layoutfix {

std::u32string utf8_to_u32(const std::string& utf8) {
    std::u32string result;
    result.reserve(utf8.size());
    std::size_t i = 0;
    while (i < utf8.size()) {
        unsigned char c = static_cast<unsigned char>(utf8[i]);
        char32_t cp = 0;
        std::size_t extra = 0;

        if ((c & 0x80) == 0) {
            cp = c;
            extra = 0;
        } else if ((c & 0xE0) == 0xC0) {
            cp = c & 0x1F;
            extra = 1;
        } else if ((c & 0xF0) == 0xE0) {
            cp = c & 0x0F;
            extra = 2;
        } else if ((c & 0xF8) == 0xF0) {
            cp = c & 0x07;
            extra = 3;
        } else {
            ++i;
            continue;
        }

        if (i + extra >= utf8.size()) break;
        bool valid = true;
        for (std::size_t j = 1; j <= extra; ++j) {
            unsigned char cc = static_cast<unsigned char>(utf8[i + j]);
            if ((cc & 0xC0) != 0x80) {
                valid = false;
                break;
            }
            cp = (cp << 6) | (cc & 0x3F);
        }

        if (valid) {
            result.push_back(cp);
            i += extra + 1;
        } else {
            ++i;
        }
    }
    return result;
}

std::string u32_to_utf8(const std::u32string& u32) {
    std::string result;
    result.reserve(u32.size() * 2);
    for (char32_t cp : u32) {
        if (cp <= 0x7F) {
            result.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FF) {
            result.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
            result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
            result.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
            result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            result.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
            result.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return result;
}

char32_t to_lower_u32(char32_t ch) {
    if (ch >= U'A' && ch <= U'Z') {
        return ch + (U'a' - U'A');
    }
    // Cyrillic А-Я (0x0410 - 0x042F) -> а-я (0x0430 - 0x044F)
    if (ch >= 0x0410 && ch <= 0x042F) {
        return ch + 0x20;
    }
    // Cyrillic Ё (0x0401) -> ё (0x0451)
    if (ch == 0x0401) {
        return 0x0451;
    }
    return ch;
}

std::u32string to_lower_u32_str(const std::u32string& str) {
    std::u32string out;
    out.reserve(str.size());
    for (char32_t ch : str) {
        out.push_back(to_lower_u32(ch));
    }
    return out;
}

bool is_alpha_u32(char32_t ch) {
    if ((ch >= U'A' && ch <= U'Z') || (ch >= U'a' && ch <= U'z')) return true;
    if ((ch >= 0x0410 && ch <= 0x044F) || ch == 0x0401 || ch == 0x0451) return true;
    return false;
}

} // namespace layoutfix
