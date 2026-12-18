// LayoutFix - Abubakir Umarov
// Student ID: 4247472

#include "engine.hpp"
#include "os_hook.hpp"
#include "utf8_utils.hpp"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include "evaluation.hpp"
#include <string>
#include <unordered_set>
#include <vector>

using namespace layoutfix;

// Standard trie used to compare lookup performance.
class StandardTrieBaseline {
public:
    struct Node {
        bool is_word = false;
        std::unordered_map<char32_t, std::unique_ptr<Node>> children;
    };

    StandardTrieBaseline() : root_(std::make_unique<Node>()) {}

    void insert(const std::u32string& word) {
        Node* curr = root_.get();
        for (char32_t ch : word) {
            auto& child = curr->children[ch];
            if (!child) {
                child = std::make_unique<Node>();
                ++node_count_;
            }
            curr = child.get();
        }
        curr->is_word = true;
    }

    bool contains(const std::u32string& word) const {
        const Node* curr = root_.get();
        for (char32_t ch : word) {
            auto it = curr->children.find(ch);
            if (it == curr->children.end()) return false;
            curr = it->second.get();
        }
        return curr->is_word;
    }

    std::size_t node_count() const noexcept { return node_count_; }

    std::size_t estimate_memory_bytes() const noexcept {
        return sizeof(*this) + estimate_node(root_.get());
    }

private:
    std::unique_ptr<Node> root_;
    std::size_t node_count_ = 1;

    std::size_t estimate_node(const Node* n) const noexcept {
        if (!n) return 0;
        std::size_t bytes = sizeof(Node) + n->children.bucket_count() * sizeof(void*)
                          + n->children.size() * (sizeof(char32_t) + sizeof(std::unique_ptr<Node>) + 16);
        for (const auto& kv : n->children) {
            bytes += estimate_node(kv.second.get());
        }
        return bytes;
    }
};

bool run_tests() {
    std::cout << "\n=== Running LayoutFix Automated Verification Suite ===\n";
    LayoutFixEngine engine(false);

    struct TestCase {
        std::string input;
        std::string expected;
        std::string description;
    };

    std::vector<TestCase> cases = {
        {"Ghbdtn vbh!", "Привет мир!", "EN->RU basic layout recovery + casing"},
        {"Руддщ цщкдв!", "Hello world!", "RU->EN basic layout recovery + casing"},
        {"Включить cdtn", "Включить свет", "DS-04 Bigram context disambiguation"},
        {"Запушить в git", "Запушить в git", "Mixed-language code-switching preservation"},
        {"Ghbdtnr", "Привет", "DS-03 BK-Tree wrong layout + typo recovery"}
    };

    int passed = 0;
    for (const auto& tc : cases) {
        engine.reset_context();
        std::string actual;
        engine.process_line(tc.input, actual);
        bool ok = (actual == tc.expected);
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << tc.description << "\n"
                  << "       Input:    \"" << tc.input << "\"\n"
                  << "       Expected: \"" << tc.expected << "\" | Actual: \"" << actual << "\"\n";
    }

    int total = static_cast<int>(cases.size());
    auto check = [&](bool ok, const char* label) {
        ++total;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << label << "\n";
    };
    UndoAction undone;
    check(engine.undo_last(undone) && undone.original_token == "Ghbdtnr" &&
          undone.corrected_token == "Привет" && undone.reason.find("BK-Tree") != std::string::npos,
          "Undo payload and reason");

    LayoutFixEngine history(false);
    check(!history.undo_last(undone), "Empty history");
    for (int i = 0; i < 33; ++i) history.process_token(i == 0 ? "vbh" : "ghbdtn");
    bool ordered = history.undo_history_size() == 32;
    for (int i = 0; i < 32; ++i)
        ordered &= history.undo_last(undone) && undone.original_token == "ghbdtn";
    check(ordered && !history.undo_last(undone), "History evicts oldest of 33 corrections");
    history.process_token("vbh");
    history.process_token("ghbdtn");
    check(history.undo_last(undone) && undone.original_token == "ghbdtn" &&
          history.undo_last(undone) && undone.original_token == "vbh", "LIFO order");

    RadixTree radix;
    radix.insert(U"push", 85);
    radix.insert(U"pull", 80);
    check(radix.has_prefix(U"p") && !radix.contains(U"pu") && radix.contains(U"pull") &&
          radix.get_frequency(U"push") == 85, "Radix edge split and partial prefix");
    radix.insert(U"pu", 10);
    check(radix.contains(U"pu") && radix.word_count() == 3, "Internal node becomes a word");

    const std::vector<std::pair<std::string, std::string>> boundaries = {
        {",eath", "буфер"}, {",eath!", "буфер!"}, {"jib,rf", "ошибка"},
        {"gjvjom", "gjvjom"}, {"hello, world!", "hello, world!"},
        {"hello,world!", "hello,world!"}, {"...Ghbdtn!", "...Привет!"},
        {"", ""}, {"123!?", "123!?"}, {"GHBDTN", "ПРИВЕТ"},
        {"<eath", "Буфер"}, {"<EATH", "БУФЕР"}, {"ujhy", "ujhy"}, {"d", "в"}, {"Z", "Z"}};
    for (const auto& example : boundaries) {
        std::string actual;
        engine.reset_context();
        engine.process_line(example.first, actual);
        check(actual == example.second, ("Line [" + example.first + "] -> [" + actual + "]").c_str());
    }
    LayoutFixEngine context(false);
    std::istringstream fixture("cdtn 100\n");
    context.load_dictionary(fixture, Layout::EN_QWERTY);
    check(context.process_token("cdtn").output_token == "cdtn", "Abbreviation wins without context");
    context.reset_context();
    context.process_token("Включить");
    check(context.process_token("cdtn").output_token == "свет", "Context changes winner");
    check(BKTree::levenshtein_distance(U"приветк", U"привет") == 1 &&
          BKTree::levenshtein_distance(U"", U"abc") == 3, "Edit distance and empty string");

    context.reset_context();
    context.process_token("ghbdtn");
    check(context.recent_input() == "ghbdtn", "Character ring exposes original input");
    context.reset_context();
    check(context.recent_input().empty(), "Context reset clears the character ring");
    std::istringstream custom("люблю 75\n");
    context.load_dictionary(custom, Layout::RU_JCUKEN);
    std::string text;
    context.process_line("k.,k.!", text);
    check(text == "люблю!", "Internal and final layout keys before real punctuation");
    const std::vector<std::u32string> words = {U"book", U"books", U"cook", U"back", U"boot"};
    BKTree metric;
    for (const auto& word : words) metric.insert(word, 1.0);
    bool agrees = true;
    for (const auto& query : {U"book", U"boon", U"cooks", U"xyz"}) {
        for (std::size_t radius = 0; radius <= 2; ++radius) {
            const auto hits = metric.search(query, radius);
            for (const auto& word : words) {
                bool present = std::any_of(hits.begin(), hits.end(),
                    [&](const FuzzyMatch& hit) { return hit.word == word; });
                agrees &= present == (BKTree::levenshtein_distance(query, word) <= radius);
            }
        }
    }
    check(agrees, "BK search agrees with exhaustive distance checks");
    LayoutFixEngine expanded;
    check(expanded.en_radix().word_count() >= 45000 && expanded.ru_radix().word_count() >= 45000,
          "Expanded English and Russian dictionaries");
    check(expanded.en_bk().size() > 8000 && expanded.ru_bk().size() > 8000,
          "Expanded BK indices");
    const std::vector<std::pair<std::string, std::string>> expanded_cases = {
        {"Ghbdtn vbh!", "Привет мир!"}, {"Руддщ цщкдв!", "Hello world!"},
        {"Ghbdtnr", "Привет"}, {"dctv", "всем"}, {"ext,ybr", "учебник"},
        {"eybdthcbntn", "университет"}, {"Ш дшлу куфвштп ищщлы.", "I like reading books."},
        {"Vyt ye;yf gjvjom.", "Мне нужна помощь."}, {"I have a new laptop.", "I have a new laptop."},
        {"hello, world!", "hello, world!"}, {"Запушить в git", "Запушить в git"},
        {"CMake", "CMake"}, {"API", "API"}, {"123!?", "123!?"}
    };
    for (const auto& example : expanded_cases) {
        expanded.reset_context();
        std::string output;
        expanded.process_line(example.first, output);
        check(output == example.second,
              ("Expanded line [" + example.first + "] -> [" + output + "]").c_str());
    }
    std::cout << "Summary: " << passed << "/" << total << " checks passed.\n";
    return passed == total;
}

std::vector<std::u32string> benchmark_dataset() {
    std::vector<std::u32string> dataset;
    dataset.reserve(100000);

    const std::vector<std::u32string> prefixes = {
        U"пере", U"под", U"раз", U"при", U"про", U"за", U"вы", U"об", U"от", U"на",
        U"inter", U"super", U"trans", U"under", U"over", U"micro", U"macro", U"auto", U"multi", U"cyber"
    };
    const std::vector<std::u32string> roots = {
        U"груз", U"пис", U"ход", U"смотр", U"дел", U"работ", U"стро", U"лож", U"нес", U"вод",
        U"form", U"port", U"struct", U"script", U"gram", U"graph", U"meter", U"scope", U"logic", U"system"
    };
    const std::vector<std::u32string> suffixes = {
        U"ать", U"ить", U"ение", U"ость", U"ный", U"тель", U"чик", U"овать", U"ая", U"ые",
        U"ing", U"tion", U"able", U"ment", U"ness", U"ical", U"ized", U"izer", U"logy", U"ous",
        U"al", U"er", U"or", U"ic", U"ly"
    };

    for (std::size_t i = 0; i < prefixes.size(); ++i) {
        for (std::size_t j = 0; j < roots.size(); ++j) {
            for (std::size_t k = 0; k < suffixes.size(); ++k) {
                for (int variant = 0; variant < 10; ++variant) {
                    std::u32string word = prefixes[i] + roots[j] + suffixes[k]
                                        + static_cast<char32_t>(U'a' + variant);
                    dataset.push_back(std::move(word));
                }
            }
        }
    }

    return dataset;
}

bool run_memory_case(const std::string& mode) {
    const auto dataset = benchmark_dataset();
    if (mode == "dataset") std::cout << dataset.size();
    else if (mode == "hash") {
        std::unordered_set<std::u32string> index(dataset.begin(), dataset.end());
        std::cout << index.size();
    } else if (mode == "trie") {
        StandardTrieBaseline index;
        for (const auto& word : dataset) index.insert(word);
        std::cout << index.node_count();
    } else if (mode == "radix") {
        RadixTree index;
        for (const auto& word : dataset) index.insert(word);
        std::cout << index.node_count();
    } else return false;
    std::cout << " entries/nodes in memory workload\n";
    return true;
}

void run_benchmarks() {
    std::cout << "100,000 synthetic keys; mean of 10,000 successful lookups\n";
    const auto dataset = benchmark_dataset();
    std::unordered_set<std::u32string> hash_set;
    StandardTrieBaseline std_trie;
    RadixTree radix_tree;

    for (const auto& w : dataset) {
        hash_set.insert(w);
        std_trie.insert(w);
        radix_tree.insert(w, 1.0);
    }

    std::size_t hash_bytes = sizeof(hash_set) + hash_set.bucket_count() * sizeof(void*);
    for (const auto& w : hash_set) {
        hash_bytes += sizeof(std::u32string) + w.capacity() * sizeof(char32_t) + 16;
    }
    std::size_t trie_bytes = std_trie.estimate_memory_bytes();
    std::size_t radix_bytes = radix_tree.estimate_memory_bytes();

    std::mt19937 rng(42);
    std::uniform_int_distribution<std::size_t> dist(0, dataset.size() - 1);
    std::vector<std::u32string> queries;
    queries.reserve(10000);
    for (int i = 0; i < 10000; ++i) queries.push_back(dataset[dist(rng)]);

    auto measure_avg_us = [&](auto&& fn) -> double {
        volatile bool sink = false;
        auto start = std::chrono::steady_clock::now();
        for (const auto& q : queries) {
            sink ^= fn(q);
        }
        auto end = std::chrono::steady_clock::now();
        (void)sink;
        return std::chrono::duration<double, std::micro>(end - start).count() / queries.size();
    };

    double hash_us = measure_avg_us([&](const std::u32string& q) { return hash_set.find(q) != hash_set.end(); });
    double trie_us = measure_avg_us([&](const std::u32string& q) { return std_trie.contains(q); });
    double radix_us = measure_avg_us([&](const std::u32string& q) { return radix_tree.contains(q); });

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n+--------------------------------+----------------+---------------+-------------------+\n";
    std::cout << "| Data Structure                 | Node Count     | Est. MiB      | Avg Lookup (us)   |\n";
    std::cout << "+--------------------------------+----------------+---------------+-------------------+\n";
    std::cout << "| std::unordered_set (Baseline)  | " << std::setw(14) << hash_set.size()
              << " | " << std::setw(13) << (hash_bytes / (1024.0 * 1024.0))
              << " | " << std::setw(17) << hash_us << " |\n";
    std::cout << "| Standard Uncompressed Trie     | " << std::setw(14) << std_trie.node_count()
              << " | " << std::setw(13) << (trie_bytes / (1024.0 * 1024.0))
              << " | " << std::setw(17) << trie_us << " |\n";
    std::cout << "| LayoutFix RadixTree (UTF-32)   | " << std::setw(14) << radix_tree.node_count()
              << " | " << std::setw(13) << (radix_bytes / (1024.0 * 1024.0))
              << " | " << std::setw(17) << radix_us << " |\n";
    std::cout << "+--------------------------------+----------------+---------------+-------------------+\n";
}

void run_interactive_demo() {
    LayoutFixEngine engine;
    std::cout << "\n=== LayoutFix Interactive Live Inspection Demo ===\n";
    std::cout << "Commands:\n"
              << "  /hook      - Attach to a supported classic Notepad field (Windows only)\n"
              << "  /undo      - Pop and print the newest correction record\n"
              << "  /reset     - Clear DS-04 Bigram context window\n"
              << "  /recent    - Show the last 256 processed token characters\n"
              << "  /context   - Compare the same input with and without context\n"
              << "  /eval      - Evaluate labelled examples and token latency\n"
              << "  /test      - Run automated verification tests\n"
              << "  /bench     - Run 100k-word RAM & latency benchmarks\n"
              << "  /quit      - Exit\n"
              << "Try typing: 'Ghbdtn vbh!', 'Включить cdtn', 'Запушить в git', or 'Ghbdtnr'\n\n";

    std::string line;
    while (true) {
        std::cout << "layoutfix> ";
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;

        if (line == "/quit") break;
        if (line == "/hook") {
            GlobalKeyboardHook hook(engine);
            hook.run();
            continue;
        }
        if (line == "/undo") {
            UndoAction undone;
            if (engine.undo_last(undone)) {
                std::cout << "  [UNDO] History record: '" << undone.corrected_token
                          << "' -> '" << undone.original_token
                          << "' (" << undone.reason << ")\n";
            } else {
                std::cout << "  [UNDO] CircularBuffer history is empty.\n";
            }
            continue;
        }
        if (line == "/reset") {
            engine.reset_context();
            std::cout << "  [CTX] Context reset.\n";
            continue;
        }
        if (line == "/test") {
            run_tests();
            continue;
        }
        if (line == "/recent") { std::cout << engine.recent_input() << "\n"; continue; }
        if (line == "/context") { run_context_demo(); continue; }
        if (line == "/eval") { run_evaluation(); continue; }
        if (line == "/bench") {
            run_benchmarks();
            continue;
        }

        std::string output;
        auto decisions = engine.process_line(line, output);
        std::cout << "  Output: " << output << "\n";
        for (const auto& d : decisions) {
            std::cout << "    * Token \"" << d.input_token << "\" -> \"" << d.output_token << "\""
                      << " | Stage: " << d.stage_used
                      << " | Latency: " << std::fixed << std::setprecision(2) << d.latency_us << " us"
                      << " | [" << d.debug_trace << "]\n";
        }
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "--test") {
            return run_tests() ? 0 : 1;
        }
        if (arg == "--memory-case") return argc == 3 && run_memory_case(argv[2]) ? 0 : 2;
        if (arg == "--eval") { run_evaluation(); return 0; }
        if (arg == "--demo") { run_interactive_demo(); return 0; }
        if (arg == "--context-demo") { run_context_demo(); return 0; }
        if (arg == "--bench") {
            run_benchmarks();
            return 0;
        }
        if (arg == "--hook") {
            LayoutFixEngine engine;
            GlobalKeyboardHook hook(engine);
            hook.run();
            return 0;
        }
    }

    if (!run_tests()) return 1;
    run_benchmarks();
    run_interactive_demo();
    return 0;
}
