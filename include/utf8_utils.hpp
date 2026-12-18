#pragma once

#include <string>

namespace layoutfix {

std::u32string utf8_to_u32(const std::string& utf8);
std::string u32_to_utf8(const std::u32string& u32);
char32_t to_lower_u32(char32_t ch);
std::u32string to_lower_u32_str(const std::u32string& str);
bool is_alpha_u32(char32_t ch);

} // namespace layoutfix
