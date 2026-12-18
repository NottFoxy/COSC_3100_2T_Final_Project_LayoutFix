#include "bk_tree.hpp"
#include <algorithm>
#include <vector>

namespace layoutfix {

std::size_t BKTree::levenshtein_distance(const std::u32string& a, const std::u32string& b) {
    if (a.size() < b.size()) return levenshtein_distance(b, a);
    const std::size_t n = a.size();
    const std::size_t m = b.size();
    if (n == 0) return m;
    if (m == 0) return n;

    std::vector<std::size_t> prev(m + 1), curr(m + 1);
    for (std::size_t j = 0; j <= m; ++j) prev[j] = j;

    for (std::size_t i = 1; i <= n; ++i) {
        curr[0] = i;
        for (std::size_t j = 1; j <= m; ++j) {
            std::size_t cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            curr[j] = std::min({
                prev[j] + 1,        // deletion
                curr[j - 1] + 1,    // insertion
                prev[j - 1] + cost  // substitution
            });
        }
        std::swap(prev, curr);
    }
    return prev[m];
}

void BKTree::insert(const std::u32string& word, double frequency) {
    if (word.empty()) return;

    if (!root_) {
        root_ = std::make_unique<Node>(word, frequency);
        ++size_;
        return;
    }

    Node* curr = root_.get();
    while (true) {
        std::size_t dist = levenshtein_distance(curr->word, word);
        if (dist == 0) {
            curr->frequency = std::max(curr->frequency, frequency);
            return;
        }
        auto it = curr->children.find(dist);
        if (it == curr->children.end()) {
            curr->children[dist] = std::make_unique<Node>(word, frequency);
            ++size_;
            return;
        }
        curr = it->second.get();
    }
}

void BKTree::search_recursive(const Node* node, const std::u32string& query,
                              std::size_t max_distance, std::vector<FuzzyMatch>& results) const {
    if (!node) return;

    std::size_t dist = levenshtein_distance(node->word, query);
    if (dist <= max_distance) {
        results.push_back(FuzzyMatch{node->word, dist, node->frequency});
    }

    std::size_t low = (dist > max_distance) ? (dist - max_distance) : 1;
    std::size_t high = dist + max_distance;

    for (const auto& [edge_dist, child_ptr] : node->children) {
        if (edge_dist >= low && edge_dist <= high) {
            search_recursive(child_ptr.get(), query, max_distance, results);
        }
    }
}

std::vector<FuzzyMatch> BKTree::search(const std::u32string& query, std::size_t max_distance) const {
    std::vector<FuzzyMatch> results;
    if (!root_ || query.empty()) return results;

    search_recursive(root_.get(), query, max_distance, results);

    std::sort(results.begin(), results.end(), [](const FuzzyMatch& a, const FuzzyMatch& b) {
        if (a.distance != b.distance) return a.distance < b.distance;
        if (a.frequency != b.frequency) return a.frequency > b.frequency;
        return a.word < b.word;
    });
    return results;
}

} // namespace layoutfix
