#include "bigram_graph.hpp"

namespace layoutfix {

void BigramGraph::add_transition(const std::u32string& prev_word, const std::u32string& next_word, double weight) {
    if (prev_word.empty() || next_word.empty() || weight <= 0.0) return;

    auto& vertex = adj_[prev_word];
    auto it = vertex.neighbors.find(next_word);
    if (it == vertex.neighbors.end()) {
        vertex.neighbors[next_word] = EdgeInfo{weight};
        ++edge_count_;
    } else {
        it->second.raw_weight += weight;
    }
    vertex.total_outgoing_weight += weight;
}

double BigramGraph::transition_score(const std::u32string& prev_word, const std::u32string& next_word) const {
    if (prev_word.empty() || next_word.empty()) return 0.0;

    auto v_it = adj_.find(prev_word);
    if (v_it == adj_.end() || v_it->second.total_outgoing_weight <= 0.0) {
        return 0.0;
    }

    const auto& neighbors = v_it->second.neighbors;
    auto e_it = neighbors.find(next_word);
    if (e_it == neighbors.end()) {
        return 0.0;
    }

    // Divide the edge weight by the total outgoing weight.
    return e_it->second.raw_weight / v_it->second.total_outgoing_weight;
}

} // namespace layoutfix
