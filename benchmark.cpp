#include "QuickSort.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

namespace {
constexpr int repetitions = 15;
constexpr int maxLength = 96;
constexpr int winsNeeded = 5;
constexpr int radius = 8;
constexpr int maxThreshold = 128;
static_assert(maxThreshold >= maxLength + radius);
constexpr int randomLengths[] = {1024, 8192, 65536};
constexpr unsigned seed = 20261212;

using Sort = void (*)(int*, int*, std::less<int>&);
struct Method {
    int k;
    const char* name;
    Sort run;
    double ratio = 0;
};
constexpr Method pureQuick{1, "quick", quick_sort_detail::quickSort<1>};
constexpr Method pureInsertion{0, "insertion", quick_sort_detail::insertionSort};

// В каждой серии все алгоритмы сортируют копии одного набора массивов.
// Результат — медиана времени сортировки одного массива, в наносекундах.
std::vector<double> measure(const std::vector<Method>& methods, int n, int batch, bool reverse) {
    std::mt19937 dataGenerator(seed + n);
    std::mt19937 orderGenerator(seed);
    std::uniform_int_distribution<int> randomValue(-1'000'000, 1'000'000);
    std::vector<int> source(batch * n), data(source.size()), expected(source.size());
    std::vector<std::array<double, repetitions>> times(methods.size());
    std::vector<std::size_t> order(methods.size());
    std::iota(order.begin(), order.end(), 0);
    std::less<int> comp;

    for (int rep = -1; rep < repetitions; ++rep) { // -1 — прогрев
        if (reverse) {
            for (int i = 0; i < batch * n; ++i) {
                source[i] = n - i % n;
                expected[i] = i % n + 1;
            }
            std::reverse(order.begin(), order.end());
        } else {
            for (int& x : source) {
                x = randomValue(dataGenerator);
            }
            expected = source;
            for (int i = 0; i < batch; ++i) {
                auto first = expected.begin() + i * n;
                std::sort(first, first + n);
            }
            std::shuffle(order.begin(), order.end(), orderGenerator);
        }

        for (auto id : order) {
            data = source;
            const auto sortRange = methods[id].run;
            const auto start = std::chrono::steady_clock::now();
            for (int i = 0; i < batch; ++i) {
                int* first = data.data() + i * n;
                sortRange(first, first + n, comp);
            }
            const auto elapsed = std::chrono::steady_clock::now() - start;
            if (data != expected) {
                std::cerr << "Wrong result: n=" << n << ", method=" << methods[id].name << ", K=" << methods[id].k << '\n';
                std::exit(EXIT_FAILURE);
            }
            if (rep >= 0) {
                times[id][rep] = std::chrono::duration<double, std::nano>(elapsed).count() / batch;
            }
        }
    }
    std::vector<double> medians;
    for (auto& row : times) {
        std::sort(row.begin(), row.end());
        medians.push_back(row[repetitions / 2]);
    }
    return medians;
}

int findCrossover(std::ostream& csv) {
    csv << "length,quicksort_ns,insertion_sort_ns\n";
    int streak = 0;
    int crossover = 0;
    bool insertionWon = false;
    for (int n = 2; n <= maxLength; ++n) {
        const auto t = measure({pureQuick, pureInsertion}, n, 4096, true);
        csv << n << ',' << t[0] << ',' << t[1] << '\n';
        if (t[1] < t[0]) {
            insertionWon = true;
        }
        streak = t[0] < t[1] ? streak + 1 : 0;
        // Первый размер в серии из пяти побед QuickSort после выигрыша вставок.
        if (!crossover && insertionWon && streak == winsNeeded) {
            crossover = n - winsNeeded + 1;
        }
    }
    return crossover;
}

// Порог в заголовке — параметр шаблона. Таблица позволяет выбрать его
// во время эксперимента, сохраняя тот же код сортировки, что и в ::sort.
struct Hybrid {
    Sort leaves;
    Sort finalPass;
};

template<std::size_t... I>
constexpr auto makeVariants(std::index_sequence<I...>) {
    return std::array<Hybrid, sizeof...(I)>{
        Hybrid{quick_sort_detail::quickSort<I + 2>, quick_sort_detail::quickSortFinal<I + 2>}...
    };
}

void compareHybrids(int crossover, std::ostream& csv) {
    constexpr auto variants = makeVariants(std::make_index_sequence<maxThreshold - 1>{});
    const int low = std::max(2, crossover - radius);
    const int high = crossover + radius;
    std::vector<Method> methods{pureQuick};
    auto addThreshold = [&](int k) {
        methods.push_back({k, "leaves", variants[k - 2].leaves});
        methods.push_back({k, "final", variants[k - 2].finalPass});
    };
    for (int k = low; k <= high; ++k) {
        addThreshold(k);
    }
    const auto nearbyEnd = methods.size();
    // Контроль за пределами окрестности, чтобы заметить минимум на её границе.
    for (int k = (high / 8 + 1) * 8; k <= maxThreshold; k += 8) {
        addThreshold(k);
    }

    csv << "threshold,mode,range";
    std::vector<std::vector<double>> timings;
    for (int n : randomLengths) {
        std::cout << "Random arrays: n=" << n << std::endl;
        csv << ",n" << n << "_ns";
        timings.push_back(measure(methods, n, 131072 / n, false));
    }
    csv << ",mean_ratio_to_quicksort\n";

    // Каждый размер имеет одинаковый вес. Меньшее отношение времени лучше.
    for (std::size_t i = 0; i < methods.size(); ++i) {
        auto& m = methods[i];
        const char* range = i == 0 ? "baseline" : (i < nearbyEnd ? "near" : "control");
        csv << m.k << ',' << m.name << ',' << range;
        for (const auto& row : timings) {
            csv << ',' << row[i];
            m.ratio += row[i] / row[0];
        }
        m.ratio /= timings.size();
        csv << ',' << std::setprecision(6) << m.ratio << std::setprecision(2) << '\n';
    }

    auto faster = [](const Method& a, const Method& b) { return a.ratio < b.ratio; };
    auto report = [](const char* label, const Method& m) {
        std::cout << label << m.name << ", K=" << m.k << ", time / quicksort=" << m.ratio << '\n';
    };
    std::cout << "Crossover neighborhood: K=" << low << ".." << high << '\n';
    report("Best hybrid nearby: ", *std::min_element(methods.begin() + 1,
                                                      methods.begin() + nearbyEnd, faster));
    report("Best including controls: ", *std::min_element(methods.begin(), methods.end(), faster));
}
} // namespace

int main() {
    std::ofstream reverse("reverse.csv");
    if (!reverse) {
        std::cerr << "Cannot write reverse.csv\n";
        return EXIT_FAILURE;
    }
    reverse << std::fixed << std::setprecision(2);
    const int crossover = findCrossover(reverse);
    reverse.close();
    if (!reverse || !crossover) {
        std::cerr << (!reverse ? "Cannot write reverse.csv\n" :
                      "No sustained crossover. Inspect reverse.csv and extend the range.\n");
        return EXIT_FAILURE;
    }
    std::cout << "Reverse arrays: crossover at n=" << crossover << std::endl;
    std::ofstream hybrid("hybrid.csv");
    if (!hybrid) {
        std::cerr << "Cannot write hybrid.csv\n";
        return EXIT_FAILURE;
    }
    hybrid << std::fixed << std::setprecision(2);
    compareHybrids(crossover, hybrid);
    hybrid.close();
    if (!hybrid) {
        std::cerr << "Cannot write hybrid.csv\n";
        return EXIT_FAILURE;
    }
}
