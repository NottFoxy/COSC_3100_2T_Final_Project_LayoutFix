#include "engine.hpp"
#include "utf8_utils.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <sstream>

namespace layoutfix {

LayoutFixEngine::LayoutFixEngine(bool expanded_dictionary)
    : expanded_dictionary_(expanded_dictionary) {
    load_default_lexicon();
    if (expanded_dictionary_) load_expanded_lexicon();
}

void LayoutFixEngine::load_expanded_lexicon() {
    struct Entry { const char* word; double weight; };
    static const Entry english[] = {
#include "../data/en_words.inc"
    };
    static const Entry russian[] = {
#include "../data/ru_words.inc"
    };
    // Index all words for exact search and frequent long words for fuzzy search.
    const auto add = [](const auto& entries, RadixTree& radix, BKTree& bk) {
        std::size_t rank = 0;
        for (const auto& entry : entries) {
            auto word = utf8_to_u32(entry.word);
            double weight = std::max(entry.weight, radix.get_frequency(word));
            radix.insert(word, weight);
            if (rank < 10000 && word.size() >= 4)
                bk.insert(word, weight);
            ++rank;
        }
    };
    add(english, en_radix_, en_bk_);
    add(russian, ru_radix_, ru_bk_);
}

void LayoutFixEngine::insert_word(const std::u32string& word, Layout lang, double freq) {
    std::u32string lower = to_lower_u32_str(word);
    if (lang == Layout::EN_QWERTY) {
        en_radix_.insert(lower, freq);
        en_bk_.insert(lower, freq);
    } else if (lang == Layout::RU_JCUKEN) {
        ru_radix_.insert(lower, freq);
        ru_bk_.insert(lower, freq);
    }
}

void LayoutFixEngine::load_default_lexicon() {
    // Core English words.
    const std::vector<std::pair<std::string, double>> en_words = {
        {"hello", 95.0}, {"world", 90.0}, {"how", 85.0}, {"are", 85.0}, {"you", 92.0},
        {"today", 75.0}, {"good", 88.0}, {"morning", 78.0}, {"please", 82.0}, {"thank", 80.0},
        {"git", 95.0}, {"push", 85.0}, {"commit", 85.0}, {"pull", 80.0}, {"branch", 75.0},
        {"code", 90.0}, {"server", 84.0}, {"linux", 82.0}, {"docker", 80.0}, {"python", 85.0},
        {"algorithm", 80.0}, {"data", 88.0}, {"structure", 82.0}, {"tree", 78.0}, {"graph", 78.0},
        {"buffer", 76.0}, {"memory", 84.0}, {"latency", 75.0}, {"system", 86.0}, {"project", 88.0},
        {"turn", 75.0}, {"on", 92.0}, {"off", 88.0}, {"the", 99.0}, {"light", 82.0},
        {"no", 90.0}, {"yes", 90.0}, {"not", 92.0}, {"run", 84.0}, {"test", 86.0},
        {"build", 82.0}, {"release", 78.0}, {"debug", 80.0}, {"fix", 85.0}, {"layout", 84.0}
    };

    // Core Russian words.
    const std::vector<std::pair<std::string, double>> ru_words = {
        {"привет", 98.0}, {"мир", 90.0}, {"как", 94.0}, {"дела", 88.0}, {"ты", 92.0},
        {"сегодня", 84.0}, {"доброе", 80.0}, {"утро", 82.0}, {"спасибо", 90.0}, {"пожалуйста", 85.0},
        {"включить", 86.0}, {"выключить", 84.0}, {"свет", 88.0}, {"дом", 86.0}, {"код", 90.0},
        {"сервер", 85.0}, {"программа", 84.0}, {"данные", 88.0}, {"дерево", 80.0}, {"граф", 80.0},
        {"буфер", 78.0}, {"память", 85.0}, {"проект", 90.0}, {"задача", 84.0}, {"работает", 86.0},
        {"запушить", 82.0}, {"закоммитить", 78.0}, {"в", 99.0}, {"на", 98.0}, {"и", 99.0},
        {"не", 98.0}, {"но", 94.0}, {"он", 92.0}, {"она", 90.0}, {"да", 94.0}, {"нет", 95.0},
        {"хорошо", 88.0}, {"быстро", 84.0}, {"ошибка", 85.0}, {"раскладка", 84.0}, {"клавиатура", 82.0}
    };

    for (const auto& [w, f] : en_words) insert_word(utf8_to_u32(w), Layout::EN_QWERTY, f);
    for (const auto& [w, f] : ru_words) insert_word(utf8_to_u32(w), Layout::RU_JCUKEN, f);

    // Word pairs used for context scoring.
    auto add_bg = [this](const std::string& a, const std::string& b, double w) {
        bigram_graph_.add_transition(to_lower_u32_str(utf8_to_u32(a)),
                                     to_lower_u32_str(utf8_to_u32(b)), w);
    };

    add_bg("привет", "мир", 15.0);
    add_bg("привет", "как", 20.0);
    add_bg("как", "дела", 25.0);
    add_bg("доброе", "утро", 30.0);
    add_bg("включить", "свет", 35.0);
    add_bg("выключить", "свет", 35.0);
    add_bg("запушить", "в", 25.0);
    add_bg("в", "git", 30.0);
    add_bg("на", "сервер", 20.0);
    add_bg("hello", "world", 30.0);
    add_bg("how", "are", 25.0);
    add_bg("are", "you", 25.0);
    add_bg("good", "morning", 25.0);
    add_bg("turn", "on", 20.0);
    add_bg("on", "the", 18.0);
    add_bg("the", "light", 22.0);
    add_bg("data", "structure", 28.0);
}

bool LayoutFixEngine::load_dictionary_file(const std::string& filepath, Layout lang) {
    std::ifstream in(filepath);
    if (!in.is_open()) return false;

    load_dictionary(in, lang);
    return !in.bad();
}

void LayoutFixEngine::load_dictionary(std::istream& in, Layout lang) {
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string word;
        double freq = 10.0;
        iss >> word;
        iss >> std::ws;
        if (!iss.eof() && (!(iss >> freq) || !std::isfinite(freq) || freq <= 0.0)) continue;
        if (!word.empty()) {
            insert_word(utf8_to_u32(word), lang, freq);
        }
    }
}

double LayoutFixEngine::score_candidate(const std::u32string& candidate, Layout lang, bool is_converted) const {
    const RadixTree& tree = (lang == Layout::EN_QWERTY) ? en_radix_ : ru_radix_;
    double unigram = tree.get_frequency(candidate);
    double bigram = bigram_graph_.transition_score(prev_context_word_, candidate);

    // Add the word weight and context score.
    double score = unigram + (bigram * 120.0);
    // Give a small bonus to the original word.
    if (!is_converted && unigram > 0.0) {
        score += 5.0;
    }
    return score;
}

TokenDecision LayoutFixEngine::process_token(const std::string& raw_token) {
    auto t_start = std::chrono::steady_clock::now();

    TokenDecision decision;
    decision.input_token = raw_token;
    decision.output_token = raw_token;

    std::u32string u32_raw = utf8_to_u32(raw_token);
    if (u32_raw.empty()) return decision;

    // Save input in the circular buffer.
    for (char32_t ch : u32_raw) {
        keystroke_window_.push_back(ch);
    }

    Layout script = mapper_.detect_script(u32_raw);
    if (script == Layout::UNKNOWN) {
        decision.stage_used = "Pass-through (Non-alphabetic)";
        return decision;
    }

    std::u32string lower_orig = to_lower_u32_str(u32_raw);
    std::u32string converted = (script == Layout::EN_QWERTY)
                                   ? mapper_.en_to_ru(u32_raw)
                                   : mapper_.ru_to_en(u32_raw);
    std::u32string lower_conv = to_lower_u32_str(converted);
    Layout target_lang = (script == Layout::EN_QWERTY) ? Layout::RU_JCUKEN : Layout::EN_QWERTY;

    // Look up both words in the radix trees.
    double orig_score = score_candidate(lower_orig, script, false);
    double conv_score = score_candidate(lower_conv, target_lang, true);

    std::ostringstream trace;
    trace << "OrigScore=" << orig_score << ", ConvScore=" << conv_score;

    if (orig_score > 0.0 || conv_score > 0.0) {
        const auto& original_index = script == Layout::EN_QWERTY ? en_radix_ : ru_radix_;
        const auto& mapped_index = target_lang == Layout::EN_QWERTY ? en_radix_ : ru_radix_;
        const bool both_known = original_index.contains(lower_orig) && mapped_index.contains(lower_conv);
        const bool stronger_context = bigram_graph_.transition_score(prev_context_word_, lower_conv)
                                    > bigram_graph_.transition_score(prev_context_word_, lower_orig);
        // Keep a valid original word unless context supports a change.
        const bool short_hint = expanded_dictionary_ && lower_orig.size() <= 2 && both_known
                             && line_hint_ == target_lang && line_hint_ != script;
        const bool keep_short = expanded_dictionary_ && lower_orig.size() <= 2
                             && line_hint_ == script && !stronger_context;
        if (!keep_short && (short_hint || (conv_score > orig_score &&
                (!expanded_dictionary_ || !both_known || stronger_context)))) {
            std::u32string cased = LayoutMapper::match_casing(converted, lower_conv);
            decision.output_token = u32_to_utf8(cased);
            decision.was_corrected = true;
            decision.stage_used = (bigram_graph_.transition_score(prev_context_word_, lower_conv) > 0.0)
                                      ? "DS-02 RadixTree + DS-04 BigramGraph"
                                      : "DS-02 RadixTree Exact";
            prev_context_word_ = lower_conv;
            undo_buffer_.push_back(UndoAction{raw_token, decision.output_token, decision.stage_used});
        } else {
            decision.stage_used = (bigram_graph_.transition_score(prev_context_word_, lower_orig) > 0.0)
                                      ? "Kept Original (DS-04 Context Verified)"
                                      : "Kept Original (DS-02 Valid Token)";
            prev_context_word_ = lower_orig;
        }
    } else if (lower_conv.size() >= 4) {
        // Use the BK-tree when exact lookup fails.
        const BKTree& target_bk = (target_lang == Layout::EN_QWERTY) ? en_bk_ : ru_bk_;
        std::size_t max_dist = (lower_conv.size() >= 6) ? 2 : 1;
        auto fuzzy_hits = target_bk.search(lower_conv, max_dist);

        // Require stronger evidence for fuzzy matches from the full dictionary.
        const bool confident = !fuzzy_hits.empty() &&
            (!expanded_dictionary_ || fuzzy_hits.front().frequency >= 75.0 ||
             (lower_conv.size() >= 5 && fuzzy_hits.front().distance == 1 &&
              (fuzzy_hits.size() == 1 || fuzzy_hits[1].distance > fuzzy_hits[0].distance ||
               fuzzy_hits[0].frequency - fuzzy_hits[1].frequency >= 6.0)));
        if (confident) {
            const auto& best = fuzzy_hits.front();
            std::u32string cased = LayoutMapper::match_casing(converted, best.word);
            decision.output_token = u32_to_utf8(cased);
            decision.was_corrected = true;
            decision.stage_used = "DS-03 BK-Tree Fuzzy (d=" + std::to_string(best.distance) + ")";
            trace << " | BKMatch=" << u32_to_utf8(best.word);
            prev_context_word_ = best.word;
            undo_buffer_.push_back(UndoAction{raw_token, decision.output_token, decision.stage_used});
        } else {
            decision.stage_used = "Unchanged (Unknown/Jargon)";
            prev_context_word_ = lower_orig;
        }
    } else {
        decision.stage_used = "Unchanged (Short Token)";
        prev_context_word_ = lower_orig;
    }

    auto t_end = std::chrono::steady_clock::now();
    decision.latency_us = std::chrono::duration<double, std::micro>(t_end - t_start).count();
    decision.debug_trace = trace.str();
    return decision;
}

std::vector<TokenDecision> LayoutFixEngine::process_line(const std::string& line, std::string& reconstructed_line) {
    std::vector<TokenDecision> decisions;
    reconstructed_line.clear();

    std::u32string u32_line = utf8_to_u32(line);
    // Use longer known words to resolve short words.
    line_hint_ = Layout::UNKNOWN;
    if (expanded_dictionary_) {
        int en_votes = 0, ru_votes = 0;
        for (std::size_t i = 0; i < u32_line.size();) {
            if (!is_alpha_u32(u32_line[i])) { ++i; continue; }
            std::size_t end = i + 1;
            while (end < u32_line.size() && is_alpha_u32(u32_line[end])) ++end;
            if (end - i >= 3) {
                auto word = to_lower_u32_str(u32_line.substr(i, end-i));
                auto script = mapper_.detect_script(word);
                auto en = script == Layout::EN_QWERTY ? word : mapper_.ru_to_en(word);
                auto ru = script == Layout::RU_JCUKEN ? word : mapper_.en_to_ru(word);
                bool en_known = en_radix_.contains(en), ru_known = ru_radix_.contains(ru);
                if (en_known && !ru_known) ++en_votes;
                if (ru_known && !en_known) ++ru_votes;
            }
            i = end;
        }
        if (en_votes >= ru_votes + 2) line_hint_ = Layout::EN_QWERTY;
        if (ru_votes >= en_votes + 2) line_hint_ = Layout::RU_JCUKEN;
    }
    const auto is_layout_key = [](char32_t ch) {
        static const std::u32string keys = U"`~[]{};:'\",.<>"; 
        return keys.find(ch) != std::u32string::npos;
    };
    auto append_word = [&](std::size_t start, std::size_t end) {
        TokenDecision decision = process_token(u32_to_utf8(u32_line.substr(start, end - start)));
        reconstructed_line += decision.output_token;
        decisions.push_back(std::move(decision));
    };

    for (std::size_t start = 0; start < u32_line.size();) {
        // Keep punctuation inside a token if it maps to a known Russian word.
        std::size_t matched_end = start;
        std::u32string mapped;
        bool has_key = false;
        bool has_letter = false;
        for (std::size_t i = start; i < u32_line.size(); ++i) {
            const char32_t ch = u32_line[i];
            const bool latin = (ch >= U'a' && ch <= U'z') || (ch >= U'A' && ch <= U'Z');
            if (!latin && !is_layout_key(ch)) break;
            has_key |= !latin;
            has_letter |= latin;
            mapped.push_back(mapper_.en_key_to_ru_lower(ch));
            if (!ru_radix_.has_prefix(mapped)) break;
            const bool boundary = i + 1 == u32_line.size() || !is_alpha_u32(u32_line[i + 1]);
            if (has_key && has_letter && boundary && ru_radix_.contains(mapped)) {
                // Keep the final period if the preceding word is valid.
                const bool final_period = expanded_dictionary_ && ch == U'.' &&
                    (i + 1 == u32_line.size() || !is_alpha_u32(u32_line[i+1])) &&
                    ru_radix_.contains(mapped.substr(0, mapped.size()-1));
                if (!final_period) matched_end = i + 1;
            }
        }

        if (matched_end > start) {
            append_word(start, matched_end);
            start = matched_end;
        } else if (is_alpha_u32(u32_line[start])) {
            std::size_t end = start + 1;
            while (end < u32_line.size() && is_alpha_u32(u32_line[end])) ++end;
            append_word(start, end);
            start = end;
        } else {
            reconstructed_line += u32_to_utf8(std::u32string(1, u32_line[start++]));
        }
    }
    line_hint_ = Layout::UNKNOWN;
    return decisions;
}

std::string LayoutFixEngine::recent_input() const {
    std::u32string text;
    for (std::size_t i = 0; i < keystroke_window_.size(); ++i)
        text.push_back(keystroke_window_.at(i));
    return u32_to_utf8(text);
}

bool LayoutFixEngine::undo_last(UndoAction& undone) {
    return undo_buffer_.pop_back(undone);
}

void LayoutFixEngine::reset_context() {
    prev_context_word_.clear();
    keystroke_window_.clear();
}

} // namespace layoutfix
