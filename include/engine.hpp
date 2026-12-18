#pragma once

#include "bigram_graph.hpp"
#include "bk_tree.hpp"
#include "circular_buffer.hpp"
#include "layout_mapper.hpp"
#include "radix_tree.hpp"

#include <istream>
#include <string>
#include <vector>

namespace layoutfix {

struct UndoAction {
    std::string original_token;
    std::string corrected_token;
    std::string reason;
};

struct TokenDecision {
    std::string input_token;
    std::string output_token;
    bool was_corrected = false;
    std::string stage_used;
    std::string debug_trace;
    double latency_us = 0.0;
};

class LayoutFixEngine {
public:
    explicit LayoutFixEngine(bool expanded_dictionary = true);

    void load_default_lexicon();
    void load_dictionary(std::istream& input, Layout lang);
    bool load_dictionary_file(const std::string& filepath, Layout lang);

    TokenDecision process_token(const std::string& raw_token);
    std::vector<TokenDecision> process_line(const std::string& line, std::string& reconstructed_line);

    std::string recent_input() const;
    bool undo_last(UndoAction& undone);
    void reset_context();

    const RadixTree& en_radix() const noexcept { return en_radix_; }
    const RadixTree& ru_radix() const noexcept { return ru_radix_; }
    const BKTree& en_bk() const noexcept { return en_bk_; }
    const BKTree& ru_bk() const noexcept { return ru_bk_; }
    const BigramGraph& context_graph() const noexcept { return bigram_graph_; }
    std::size_t undo_history_size() const noexcept { return undo_buffer_.size(); }

private:
    bool expanded_dictionary_;
    Layout line_hint_ = Layout::UNKNOWN;
    LayoutMapper mapper_;
    RadixTree en_radix_;
    RadixTree ru_radix_;
    BKTree en_bk_;
    BKTree ru_bk_;
    BigramGraph bigram_graph_;

    CircularBuffer<char32_t, 256> keystroke_window_;
    CircularBuffer<UndoAction, 32> undo_buffer_;
    std::u32string prev_context_word_;

    void load_expanded_lexicon();
    void insert_word(const std::u32string& word, Layout lang, double freq = 1.0);
    double score_candidate(const std::u32string& candidate, Layout lang, bool is_converted) const;
};

} // namespace layoutfix
