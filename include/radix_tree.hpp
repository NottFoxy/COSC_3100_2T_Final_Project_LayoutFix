#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace layoutfix {

class RadixTree {
public:
    struct Node {
        std::u32string edge_label;
        bool is_word = false;
        double unigram_freq = 0.0;
        std::vector<std::unique_ptr<Node>> children;

        explicit Node(std::u32string label = U"", bool word = false, double freq = 0.0)
            : edge_label(std::move(label)), is_word(word), unigram_freq(freq) {}
    };

    RadixTree();

    void insert(const std::u32string& word, double frequency = 1.0);
    bool contains(const std::u32string& word) const;
    bool has_prefix(const std::u32string& prefix) const;
    double get_frequency(const std::u32string& word) const;

    std::size_t word_count() const noexcept { return word_count_; }
    std::size_t node_count() const noexcept { return node_count_; }
    std::size_t estimate_memory_bytes() const noexcept;

private:
    std::unique_ptr<Node> root_;
    std::size_t word_count_ = 0;
    std::size_t node_count_ = 1;

    static std::size_t common_prefix_length(const std::u32string& a, std::size_t a_offset,
                                            const std::u32string& b);
    std::size_t estimate_node_bytes(const Node* node) const noexcept;
};

} // namespace layoutfix
