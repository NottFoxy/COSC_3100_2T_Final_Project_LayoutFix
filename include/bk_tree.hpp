#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace layoutfix {

struct FuzzyMatch {
    std::u32string word;
    std::size_t distance;
    double frequency;
};

class BKTree {
public:
    BKTree() = default;

    void insert(const std::u32string& word, double frequency = 1.0);
    std::vector<FuzzyMatch> search(const std::u32string& query, std::size_t max_distance) const;

    static std::size_t levenshtein_distance(const std::u32string& a, const std::u32string& b);
    std::size_t size() const noexcept { return size_; }

private:
    struct Node {
        std::u32string word;
        double frequency;
        std::unordered_map<std::size_t, std::unique_ptr<Node>> children;

        Node(std::u32string w, double freq) : word(std::move(w)), frequency(freq) {}
    };

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;

    void search_recursive(const Node* node, const std::u32string& query,
                          std::size_t max_distance, std::vector<FuzzyMatch>& results) const;
};

} // namespace layoutfix
