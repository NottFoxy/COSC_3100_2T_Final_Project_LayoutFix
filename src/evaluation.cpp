#include "evaluation.hpp"
#include "engine.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

using layoutfix::LayoutFixEngine;

// Each row contains input and expected output. Vbh has two possible meanings.
struct Label { const char* input; const char* expected; };
static const Label labels[] = {
    {"Ghbdtn", "Привет"}, {"vbh", "мир"}, {"Руддщ", "Hello"}, {"цщкдв", "world"},
    {"Ghbdtnr", "Привет"}, {",eath", "буфер"}, {"jib,rf", "ошибка"}, {"cdtn", "свет"},
    {"руддщ", "hello"}, {"ghbdtn!", "привет!"}, {"GHBDTN", "ПРИВЕТ"},
    {"Vbh", "Мир"}, {"dctv", "всем"}, {"руддщ!", "hello!"},
    {"hello", "hello"}, {"world", "world"}, {"git", "git"}, {"CMake", "CMake"},
    {"Vbh", "Vbh"}, {"Docker", "Docker"}, {"hello, world!", "hello, world!"},
    {"Запушить в git", "Запушить в git"}, {"XQZ", "XQZ"}, {"Жук", "Жук"},
    {"123", "123"}, {"", ""}, {"GitHub", "GitHub"}, {"data", "data"}
};

void run_context_demo() {
    LayoutFixEngine engine(false);
    std::istringstream fixture("cdtn 100\n");
    engine.load_dictionary(fixture, layoutfix::Layout::EN_QWERTY);
    for (const auto& input : {"cdtn", "Включить cdtn"}) {
        engine.reset_context();
        std::string output;
        auto decisions = engine.process_line(input, output);
        std::cout << input << " -> " << output << " | " << decisions.back().debug_trace << '\n';
    }
}

static void measure_tokens(const char* group, const std::vector<std::string>& inputs) {
    LayoutFixEngine engine;
    std::vector<double> elapsed;
    for (int round = 0; round <= 1000; ++round) {
        for (const auto& input : inputs) {
            engine.reset_context();
            auto start = std::chrono::steady_clock::now();
            auto result = engine.process_token(input);
            auto end = std::chrono::steady_clock::now();
            if (round) elapsed.push_back(std::chrono::duration<double, std::micro>(end-start).count());
        }
    }
    std::sort(elapsed.begin(), elapsed.end());
    const auto percentile = [&](std::size_t p) { return elapsed[(p * elapsed.size() + 99) / 100 - 1]; };
    std::cout << group << " | n=" << elapsed.size() << " | p50=" << percentile(50)
              << " us | p99=" << percentile(99) << " us\n";
}

namespace {
struct EvaluationCase { const char* group; const char* input; const char* expected; };
const EvaluationCase extended_cases[] = {
#include "../data/evaluation_cases.inc"
};
const EvaluationCase holdout_cases[] = {
#include "../data/holdout_cases.inc"
};
struct Counts {
    int total = 0, correct = 0, correct_changes = 0, wrong_changes = 0, missed = 0, correct_keeps = 0;
    void add(const std::string& input, const std::string& expected, const std::string& output) {
        ++total;
        const bool required = input != expected;
        const bool changed = input != output;
        correct += output == expected;
        correct_changes += required && output == expected;
        wrong_changes += changed && output != expected;
        missed += required && output != expected;
        correct_keeps += !required && !changed;
    }
    void print() const {
        std::cout << correct << "/" << total << " correct, " << correct_changes
                  << " correct changes, " << wrong_changes << " wrong changes, "
                  << missed << " missed targets, " << correct_keeps << " correct keeps";
    }
};
void compare_extended(bool expanded, const EvaluationCase* cases, std::size_t count) {
    LayoutFixEngine engine(expanded);
    std::cout << "\n" << (expanded ? "Expanded" : "Core-only")
              << " dictionary: EN=" << engine.en_radix().word_count()
              << ", RU=" << engine.ru_radix().word_count()
              << "; BK EN=" << engine.en_bk().size() << ", RU=" << engine.ru_bk().size() << "\n";
    Counts overall;
    std::map<std::string, Counts> groups;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& row = cases[i];
        engine.reset_context();
        std::string output;
        engine.process_line(row.input, output);
        overall.add(row.input, row.expected, output);
        groups[row.group].add(row.input, row.expected, output);
        if (expanded && output != row.expected)
            std::cout << "Mismatch [" << row.group << "] [" << row.input << "] expected ["
                      << row.expected << "] got [" << output << "]\n";
    }
    for (const auto& [name, counts] : groups) { std::cout << name << ": "; counts.print(); std::cout << "\n"; }
    std::cout << "Overall: "; overall.print();
    std::cout << " | Accuracy=" << 100.0 * overall.correct / overall.total
              << "% | Precision=" << 100.0 * overall.correct_changes / (overall.correct_changes + overall.wrong_changes)
              << "% | Recall=" << 100.0 * overall.correct_changes / (overall.correct_changes + overall.missed) << "%\n";
}
}
void run_evaluation() {
    LayoutFixEngine engine(false);
    std::cout << "Legacy 28-case fixture (core-only)\n";
    int correct = 0, false_changes = 0, missed = 0, kept = 0;
    for (const auto& row : labels) {
        engine.reset_context();
        std::string output;
        engine.process_line(row.input, output);
        const bool required = std::string(row.input) != row.expected;
        const bool changed = output != row.input;
        if (required && output == row.expected) ++correct;
        if (changed && output != row.expected) ++false_changes;
        if (required && output != row.expected) ++missed;
        if (!required && !changed) ++kept;
        if (output != row.expected)
            std::cout << "Mismatch [" << row.input << "] expected [" << row.expected << "] got [" << output << "]\n";
    }
    std::cout << std::fixed << std::setprecision(2)
              << "Labelled examples: " << sizeof(labels)/sizeof(labels[0])
              << " | correct changes=" << correct << " | incorrect changes=" << false_changes
              << " | missed targets=" << missed << " | correct keeps=" << kept << '\n'
              << "Precision=" << 100.0*correct/(correct+false_changes)
              << "% | recall=" << 100.0*correct/(correct+missed) << "%\n";
    std::cout << "\nDevelopment evaluation (150 cases)\n";
    compare_extended(false, extended_cases, std::size(extended_cases));
    compare_extended(true, extended_cases, std::size(extended_cases));
    std::cout << "\nAdditional evaluation (60 cases)\n";
    compare_extended(false, holdout_cases, std::size(holdout_cases));
    compare_extended(true, holdout_cases, std::size(holdout_cases));
    std::cout << "\nExpanded dictionary token timing\n";
    measure_tokens("Exact", {"Ghbdtn", "hello", "vbh", "Руддщ"});
    measure_tokens("Fuzzy fallback", {"Ghbdtnr", "ghbdtnrr", "wxyz", "xqzxzx"});
}
