#pragma once

#include <string>
#include <unordered_map>

namespace layoutfix {

enum class Layout {
    UNKNOWN,
    EN_QWERTY,
    RU_JCUKEN
};

class LayoutMapper {
public:
    LayoutMapper();
    char32_t en_key_to_ru_lower(char32_t ch) const;

    std::u32string en_to_ru(const std::u32string& input) const;
    std::u32string ru_to_en(const std::u32string& input) const;
    Layout detect_script(const std::u32string& input) const;
    static std::u32string match_casing(const std::u32string& source, const std::u32string& target);

private:
    std::unordered_map<char32_t, char32_t> en_to_ru_map_;
    std::unordered_map<char32_t, char32_t> ru_to_en_map_;
};

} // namespace layoutfix
