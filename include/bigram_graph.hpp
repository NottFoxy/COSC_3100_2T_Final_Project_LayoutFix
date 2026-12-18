#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>

namespace layoutfix {

class BigramGraph {
public:
    BigramGraph() = default;

    void add_transition(const std::u32string& prev_word, const std::u32string& next_word, double weight = 1.0);
    double transition_score(const std::u32string& prev_word, const std::u32string& next_word) const;
    std::size_t edge_count() const noexcept { return edge_count_; }
    std::size_t vertex_count() const noexcept { return adj_.size(); }

private:
    struct EdgeInfo {
        double raw_weight = 0.0;
    };

    struct VertexData {
        double total_outgoing_weight = 0.0;
        std::unordered_map<std::u32string, EdgeInfo> neighbors;
    };

    std::unordered_map<std::u32string, VertexData> adj_;
    std::size_t edge_count_ = 0;
};

} // namespace layoutfix
