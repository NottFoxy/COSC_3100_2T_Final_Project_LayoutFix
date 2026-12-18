#include "radix_tree.hpp"
#include <algorithm>

namespace layoutfix {

RadixTree::RadixTree() : root_(std::make_unique<Node>()) {}

std::size_t RadixTree::common_prefix_length(const std::u32string& a, std::size_t a_offset,
                                            const std::u32string& b) {
    std::size_t len = 0;
    while (a_offset + len < a.size() && len < b.size() && a[a_offset + len] == b[len]) {
        ++len;
    }
    return len;
}

void RadixTree::insert(const std::u32string& word, double frequency) {
    if (word.empty()) return;

    Node* curr = root_.get();
    std::size_t word_idx = 0;

    while (word_idx < word.size()) {
        char32_t first_char = word[word_idx];
        Node* matching_child = nullptr;

        for (auto& child : curr->children) {
            if (!child->edge_label.empty() && child->edge_label[0] == first_char) {
                matching_child = child.get();
                break;
            }
        }

        // Create a new leaf if no edge matches.
        if (!matching_child) {
            curr->children.push_back(
                std::make_unique<Node>(word.substr(word_idx), true, frequency));
            ++node_count_;
            ++word_count_;
            return;
        }

        std::size_t cp_len = common_prefix_length(word, word_idx, matching_child->edge_label);

        // Follow the edge if its label fully matches.
        if (cp_len == matching_child->edge_label.size()) {
            word_idx += cp_len;
            curr = matching_child;
            if (word_idx == word.size()) {
                if (!curr->is_word) {
                    curr->is_word = true;
                    ++word_count_;
                }
                curr->unigram_freq = std::max(curr->unigram_freq, frequency);
                return;
            }
        } else {
            // Split the edge if only part of the label matches.
            std::u32string common_part = matching_child->edge_label.substr(0, cp_len);
            std::u32string remainder_old = matching_child->edge_label.substr(cp_len);

            auto split_node = std::make_unique<Node>(remainder_old, matching_child->is_word, matching_child->unigram_freq);
            split_node->children = std::move(matching_child->children);

            matching_child->edge_label = std::move(common_part);
            matching_child->is_word = false;
            matching_child->unigram_freq = 0.0;
            matching_child->children.clear();
            matching_child->children.push_back(std::move(split_node));
            ++node_count_;

            word_idx += cp_len;
            if (word_idx == word.size()) {
                matching_child->is_word = true;
                matching_child->unigram_freq = frequency;
                ++word_count_;
            } else {
                matching_child->children.push_back(
                    std::make_unique<Node>(word.substr(word_idx), true, frequency));
                ++node_count_;
                ++word_count_;
            }
            return;
        }
    }
}

bool RadixTree::contains(const std::u32string& word) const {
    return get_frequency(word) > 0.0;
}

double RadixTree::get_frequency(const std::u32string& word) const {
    if (word.empty()) return 0.0;

    const Node* curr = root_.get();
    std::size_t word_idx = 0;

    while (word_idx < word.size()) {
        char32_t first_char = word[word_idx];
        const Node* next_node = nullptr;

        for (const auto& child : curr->children) {
            if (!child->edge_label.empty() && child->edge_label[0] == first_char) {
                next_node = child.get();
                break;
            }
        }

        if (!next_node) return 0.0;

        std::size_t cp_len = common_prefix_length(word, word_idx, next_node->edge_label);
        if (cp_len < next_node->edge_label.size()) {
            return 0.0;
        }

        word_idx += cp_len;
        curr = next_node;
    }

    return curr->is_word ? curr->unigram_freq : 0.0;
}

bool RadixTree::has_prefix(const std::u32string& prefix) const {
    if (prefix.empty()) return true;

    const Node* curr = root_.get();
    std::size_t idx = 0;

    while (idx < prefix.size()) {
        char32_t first_char = prefix[idx];
        const Node* next_node = nullptr;

        for (const auto& child : curr->children) {
            if (!child->edge_label.empty() && child->edge_label[0] == first_char) {
                next_node = child.get();
                break;
            }
        }

        if (!next_node) return false;

        std::size_t cp_len = common_prefix_length(prefix, idx, next_node->edge_label);
        if (idx + cp_len == prefix.size()) {
            return true; // The prefix matches this edge.
        }
        if (cp_len < next_node->edge_label.size()) {
            return false;
        }
        idx += cp_len;
        curr = next_node;
    }

    return true;
}

std::size_t RadixTree::estimate_node_bytes(const Node* node) const noexcept {
    if (!node) return 0;
    std::size_t bytes = sizeof(Node)
                      + node->edge_label.capacity() * sizeof(char32_t)
                      + node->children.capacity() * sizeof(std::unique_ptr<Node>);
    for (const auto& child : node->children) {
        bytes += estimate_node_bytes(child.get());
    }
    return bytes;
}

std::size_t RadixTree::estimate_memory_bytes() const noexcept {
    return sizeof(*this) + estimate_node_bytes(root_.get());
}

} // namespace layoutfix
