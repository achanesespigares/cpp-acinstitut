// Check for chapter 26: the answers, the threads, the version without a table and the facts about the text.
// It needs quijote.txt in its folder (26-words-a.copia). With the argument “threads”, only the threads
// (for ThreadSanitizer).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

std::string read_all(const std::string& name) {
    std::ifstream f{name, std::ios::binary};
    if (!f) {
        throw std::runtime_error{"Can't read " + name};
    }
    std::string text(std::filesystem::file_size(name), '\0');
    f.read(text.data(), text.size());
    return text;
}

int letter(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

void lowercase(std::string& t) {
    for (std::size_t i = 0; i < t.size(); i++) {
        const int k = letter(t, i);
        if (k == 1 && t[i] <= 'Z') {
            t[i] += 'a' - 'A';
        }
        if (k == 2) {
            i++;
            if (static_cast<unsigned char>(t[i]) <= 0x9E) {
                t[i] += 0x20;
            }
        }
    }
}

std::vector<std::string_view> words(std::string_view t) {
    std::vector<std::string_view> all;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letter(t, i) == 0) {
            i++;
        } else {
            const std::size_t start = i;
            while (i < t.size() && letter(t, i) > 0) {
                i += letter(t, i);
            }
            all.push_back(t.substr(start, i - start));
        }
    }
    return all;
}

struct Count {
    std::string_view word;
    long times;
};

bool before(const Count& a, const Count& b) {
    if (a.times != b.times) {
        return a.times > b.times;
    }
    return a.word < b.word;
}

template <typename Map> std::vector<Count> sorted_counts(const Map& times) {
    std::vector<Count> list;
    list.reserve(times.size());
    for (const auto& [word, n] : times) {
        list.push_back({word, n});
    }
    std::ranges::sort(list, before);
    return list;
}

// The one in section 4.
std::vector<Count> count(const std::vector<std::string_view>& all) {
    std::unordered_map<std::string_view, long> times;
    for (const std::string_view p : all) {
        times[p]++;
    }
    return sorted_counts(times);
}

// Section 8: counting while splitting, with reserve.
std::vector<Count> count(std::string_view t, long& total) {
    std::unordered_map<std::string_view, long> times;
    times.reserve(32768);
    std::size_t i = 0;
    while (i < t.size()) {
        if (letter(t, i) == 0) {
            i++;
        } else {
            const std::size_t start = i;
            while (i < t.size() && letter(t, i) > 0) {
                i += letter(t, i);
            }
            times[t.substr(start, i - start)]++;
            total++;
        }
    }
    return sorted_counts(times);
}

// Section 9: the same loop, without reserve, returning the table.
std::unordered_map<std::string_view, long> times_in(std::string_view t, long& total) {
    std::unordered_map<std::string_view, long> times;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letter(t, i) == 0) {
            i++;
        } else {
            const std::size_t start = i;
            while (i < t.size() && letter(t, i) > 0) {
                i += letter(t, i);
            }
            times[t.substr(start, i - start)]++;
            total++;
        }
    }
    return times;
}

std::size_t move_forward(std::string_view t, std::size_t m) {
    while (m < t.size() && (letter(t, m) > 0 || (static_cast<unsigned char>(t[m]) & 0xC0) == 0x80)) {
        m++;
    }
    return m;
}

std::size_t cut_point(std::string_view t) {
    std::size_t m = t.size() / 2;
    while (m < t.size() && (letter(t, m) > 0 || (static_cast<unsigned char>(t[m]) & 0xC0) == 0x80)) {
        m++;
    }
    return m;
}

// Section 10: without a table.
std::vector<Count> count_without_table(std::vector<std::string_view> all) {
    std::ranges::sort(all);
    std::vector<Count> list;
    for (std::size_t i = 0; i < all.size();) {
        std::size_t j = i;
        while (j < all.size() && all[j] == all[i]) {
            j++;
        }
        list.push_back({all[i], static_cast<long>(j - i)});
        i = j;
    }
    std::ranges::sort(list, before);
    return list;
}

// Exercise 8.
struct Djb2 {
    std::size_t operator()(std::string_view s) const {
        std::size_t h = 5381;
        for (const unsigned char c : s) {
            h = h * 33 + c;
        }
        return h;
    }
};

template <typename Map> void buckets(const char* name, const Map& v) {
    std::size_t empty_ones = 0;
    std::size_t larger = 0;
    for (std::size_t b = 0; b < v.bucket_count(); b++) {
        empty_ones += v.bucket_size(b) == 0;
        larger = std::max(larger, v.bucket_size(b));
    }
    std::println("{}: {} buckets, {} empty, the fullest one with {}, {:.3f} words per bucket",
                 name, v.bucket_count(), empty_ones, larger, v.load_factor());
}

void show(const char* title, long total, const std::vector<Count>& list) {
    std::println("== {}", title);
    std::println("{} words, {} different", total, list.size());
    for (std::size_t j = 0; j < 10 && j < list.size(); j++) {
        std::println("{:7} {}", list[j].times, list[j].word);
    }
}

// Section 9 (and exercise 7): counting in several threads, cutting at the given points.
std::vector<Count> in_threads(std::string_view t, const std::vector<std::size_t>& cuts, long& total) {
    std::vector<std::size_t> edges{0};
    edges.insert(edges.end(), cuts.begin(), cuts.end());
    edges.push_back(t.size());
    const std::size_t n = edges.size() - 1;
    std::vector<long> totals(n, 0);
    std::vector<std::unordered_map<std::string_view, long>> tables(n);
    {
        std::vector<std::jthread> threads;
        for (std::size_t k = 0; k < n; k++) {
            threads.emplace_back([&tables, &totals, t, &edges, k] {
                tables[k] = times_in(t.substr(edges[k], edges[k + 1] - edges[k]), totals[k]);
            });
        }
    }
    for (std::size_t k = 1; k < n; k++) {
        for (const auto& [word, times] : tables[k]) {
            tables[0][word] += times;
        }
    }
    for (const long x : totals) {
        total += x;
    }
    return sorted_counts(tables[0]);
}

int main(int argc, char** argv) {
    std::string text = read_all("quijote.txt");
    const std::string original = text;
    lowercase(text);
    const std::string_view t = text;

    if (argc > 1 && std::string_view{argv[1]} == "threads") {
        long total = 0;
        const std::vector<Count> two = in_threads(t, {cut_point(t)}, total);
        show("two threads", total, two);
        return 0;
    }

    const std::vector<std::string_view> all = words(text);
    const std::vector<Count> list = count(all);
    show("section 5", static_cast<long>(all.size()), list);

    {
        long total = 0;
        const std::vector<Count> l8 = count(t, total);
        show("section 8, counting while splitting", total, l8);
    }

    std::println("== section 9");
    std::println("middle {} · cut {}", t.size() / 2, cut_point(t));
    std::println("around the middle: “{}”", original.substr(t.size() / 2 - 9, 18));
    {
        long total = 0;
        const std::vector<Count> two = in_threads(t, {cut_point(t)}, total);
        show("two threads", total, two);
        long wrong = 0;
        const auto split = in_threads(t, {t.size() / 2}, wrong);
        std::println("cutting at the exact middle: {} words, {} different", wrong, split.size());
    }

    show("section 10, without a table", static_cast<long>(all.size()), count_without_table(all));

    std::println("== exercise 1");
    for (const std::string_view name : {"quijote", "sancho", "dulcinea", "rocinante", "trujamán"}) {
        const auto p = std::ranges::find(list, name, &Count::word);
        std::println("{}: {} times, place {}", name, p->times, p - list.begin() + 1);
    }

    std::println("== exercise 2");
    {
        const std::vector<std::string_view> without = words(original);
        const auto l2 = count(without);
        show("without lowercase", static_cast<long>(without.size()), l2);
        for (const std::string_view name : {"Que", "Sancho"}) {
            const auto p = std::ranges::find(l2, name, &Count::word);
            std::println("{}: {} times", name, p->times);
        }
    }

    std::println("== exercise 3");
    const Count longest = std::ranges::max(list, {}, [](const Count& c) { return c.word.size(); });
    std::println("{}, {} bytes", longest.word, longest.word.size());

    std::println("== exercise 4");
    {
        std::unordered_map<std::string_view, long> times;
        for (const std::string_view p : all) {
            times[p]++;
        }
        std::vector<Count> l4;
        for (const auto& [word, n] : times) {
            l4.push_back({word, n});
        }
        std::ranges::partial_sort(l4, l4.begin() + 10, [](const Count& a, const Count& b) {
            if (a.times != b.times) {
                return a.times > b.times;
            }
            return a.word < b.word;
        });
        bool equal = true;
        for (std::size_t j = 0; j < 10; j++) {
            equal = equal && l4[j].word == list[j].word && l4[j].times == list[j].times;
        }
        std::println("partial_sort, the first ten are equal: {}", equal);
    }

    std::println("== exercise 5");
    std::println("only once: {}", std::ranges::count_if(list, [](const Count& c) { return c.times == 1; }));

    std::println("== exercise 7");
    {
        const std::size_t c1 = move_forward(t, t.size() / 3);
        const std::size_t c2 = move_forward(t, 2 * t.size() / 3);
        std::println("cuts at {} and {}", c1, c2);
        long total = 0;
        const std::vector<Count> three = in_threads(t, {c1, c2}, total);
        show("three threads", total, three);
    }

    std::println("== exercise 8");
    {
        std::unordered_map<std::string_view, long> a;
        std::unordered_map<std::string_view, long, Djb2> b;
        std::vector<std::size_t> growth{a.bucket_count()};
        for (const std::string_view p : all) {
            a[p]++;
            b[p]++;
            if (a.bucket_count() != growth.back()) {
                growth.push_back(a.bucket_count());
            }
        }
        buckets("std::hash", a);
        buckets("djb2", b);
        std::println("at random, empty: {:.0f}", static_cast<double>(a.bucket_count()) * std::exp(-a.load_factor()));
        show("with djb2", static_cast<long>(all.size()), sorted_counts(b));
        std::print("buckets as it grows:");
        for (const std::size_t c : growth) {
            std::print(" {}", c);
        }
        std::println(" (it grows {} times)", growth.size() - 1);
    }

    std::println("== connections: different words as you read");
    {
        std::unordered_set<std::string_view> seen;
        for (std::size_t j = 0; j < all.size(); j++) {
            seen.insert(all[j]);
            if (j + 1 == 10'000 || j + 1 == 100'000 || j + 1 == all.size()) {
                std::println("{} words: {} different", j + 1, seen.size());
            }
        }
    }

    std::println("== sizes");
    std::println("string_view {} bytes · string {} bytes, {} fit inside", sizeof(std::string_view), sizeof(std::string),
                 std::string{}.capacity());
    long long_ones = 0;
    std::unordered_set<std::string_view> different_long_ones;
    for (const std::string_view p : all) {
        if (p.size() > 15) {
            long_ones++;
            different_long_ones.insert(p);
        }
    }
    std::println("words longer than 15 bytes: {} times, {} different", long_ones, different_long_ones.size());
}
