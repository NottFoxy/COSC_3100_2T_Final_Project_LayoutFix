#include "layout_mapper.hpp"
#include "utf8_utils.hpp"

namespace layoutfix {

LayoutMapper::LayoutMapper() {
    const std::u32string en =
        U"`1234567890-=qwertyuiop[]\\asdfghjkl;'zxcvbnm,./"
        U"~!@#$%^&*()_+QWERTYUIOP{}|ASDFGHJKL:\"ZXCVBNM<>?";
    const std::u32string ru =
        U"ё1234567890-=йцукенгшщзхъ\\фывапролджэячсмитьбю."
        U"Ё!\"№;%:?*()_+ЙЦУКЕНГШЩЗХЪ/ФЫВАПРОЛДЖЭЯЧСМИТЬБЮ,";

    const std::size_t len = en.size() < ru.size() ? en.size() : ru.size();
    for (std::size_t i = 0; i < len; ++i) {
        en_to_ru_map_[en[i]] = ru[i];
        ru_to_en_map_[ru[i]] = en[i];
    }
}

char32_t LayoutMapper::en_key_to_ru_lower(char32_t ch) const {
    auto it = en_to_ru_map_.find(ch);
    return to_lower_u32(it == en_to_ru_map_.end() ? ch : it->second);
}

std::u32string LayoutMapper::en_to_ru(const std::u32string& input) const {
    std::u32string out;
    out.reserve(input.size());
    for (char32_t ch : input) {
        auto it = en_to_ru_map_.find(ch);
        out.push_back(it != en_to_ru_map_.end() ? it->second : ch);
    }
    return out;
}

std::u32string LayoutMapper::ru_to_en(const std::u32string& input) const {
    std::u32string out;
    out.reserve(input.size());
    for (char32_t ch : input) {
        auto it = ru_to_en_map_.find(ch);
        out.push_back(it != ru_to_en_map_.end() ? it->second : ch);
    }
    return out;
}

Layout LayoutMapper::detect_script(const std::u32string& input) const {
    std::size_t latin_count = 0;
    std::size_t cyrillic_count = 0;
    for (char32_t ch : input) {
        if ((ch >= U'A' && ch <= U'Z') || (ch >= U'a' && ch <= U'z')) {
            ++latin_count;
        } else if ((ch >= 0x0410 && ch <= 0x044F) || ch == 0x0401 || ch == 0x0451) {
            ++cyrillic_count;
        }
    }
    if (latin_count == 0 && cyrillic_count == 0) return Layout::UNKNOWN;
    return latin_count >= cyrillic_count ? Layout::EN_QWERTY : Layout::RU_JCUKEN;
}

std::u32string LayoutMapper::match_casing(const std::u32string& source, const std::u32string& target) {
    if (source.empty() || target.empty()) return target;

    auto is_upper = [](char32_t ch) {
        return (ch >= U'A' && ch <= U'Z') || (ch >= 0x0410 && ch <= 0x042F) || ch == 0x0401;
    };
    auto to_upper = [](char32_t ch) -> char32_t {
        if (ch >= U'a' && ch <= U'z') return ch - (U'a' - U'A');
        if (ch >= 0x0430 && ch <= 0x044F) return ch - 0x20;
        if (ch == 0x0451) return 0x0401;
        return ch;
    };

    bool all_upper = true;
    std::size_t alpha_count = 0;
    for (char32_t ch : source) {
        if (is_alpha_u32(ch)) {
            ++alpha_count;
            if (!is_upper(ch)) all_upper = false;
        }
    }

    std::u32string result = target;
    if (alpha_count > 1 && all_upper) {
        for (char32_t& ch : result) ch = to_upper(ch);
        return result;
    }

    if (is_upper(source[0])) {
        result[0] = to_upper(result[0]);
    }
    return result;
}

} // namespace layoutfix
