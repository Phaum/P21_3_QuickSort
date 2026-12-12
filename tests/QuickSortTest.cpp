#include "QuickSort.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace {

TEST(QuickSort, EmptyAndSingleElementRanges) {
    auto compare = [](int, int) {
        ADD_FAILURE() << "A range with fewer than two elements must not use the comparator";
        return false;
    };

    int* empty = nullptr;
    int value = 42;
    ::sort(empty, empty, compare);
    ::sort(&value, &value, compare);
    ::sort(&value, &value + 1, compare);
    EXPECT_EQ(value, 42);
}

TEST(QuickSort, TwoElementsAndIntegerLimits) {
    constexpr int low = std::numeric_limits<int>::min();
    constexpr int high = std::numeric_limits<int>::max();
    std::array values{high, low};
    ::sort(values.data(), values.data() + values.size(), std::less<int>{});
    EXPECT_EQ(values, (std::array{low, high}));
}

TEST(QuickSort, SortsOnlyRequestedRange) {
    std::vector<int> values(2 * quick_sort_detail::insertionThreshold + 2);
    std::iota(values.rbegin(), values.rend(), 10);
    auto expected = values;
    std::sort(expected.begin() + 1, expected.end() - 1);

    ::sort(values.data() + 1, values.data() + values.size() - 1, std::less<int>{});
    EXPECT_EQ(values, expected);
}

TEST(QuickSort, WithFunctionPointerInDescendingOrder) {
    auto greater = +[](const int& a, const int& b) { return a > b; };
    std::vector<int> values(1024);
    std::iota(values.begin(), values.end(), -512);
    auto expected = values;
    std::reverse(expected.begin(), expected.end());

    ::sort(values.data(), values.data() + values.size(), greater);
    EXPECT_EQ(values, expected);
}

TEST(QuickSort, SortedAndReverseInputs) {
    std::vector<int> expected(1024);
    std::iota(expected.begin(), expected.end(), 0);
    auto values = expected;

    ::sort(values.data(), values.data() + values.size(), std::less<int>{});
    EXPECT_EQ(values, expected);

    std::reverse(values.begin(), values.end());
    ::sort(values.data(), values.data() + values.size(), std::less<int>{});
    EXPECT_EQ(values, expected);
}

TEST(QuickSort, AllEqualElements) {
    std::vector<int> values(10'000, 7);
    const auto expected = values;
    ::sort(values.data(), values.data() + values.size(), std::less<int>{});
    EXPECT_EQ(values, expected);
}

TEST(QuickSort, AroundInsertionThreshold) {
    constexpr auto threshold = quick_sort_detail::insertionThreshold;
    std::mt19937 generator(832);
    std::uniform_int_distribution<int> distribution(-3, 3);

    for (auto length : {threshold - 1, threshold, threshold + 1}) {
        for (int trial = 0; trial < 40; ++trial) {
            SCOPED_TRACE(length);
            std::vector<int> values(length);
            std::generate(values.begin(), values.end(), [&] { return distribution(generator); });
            auto expected = values;
            std::sort(expected.begin(), expected.end());
            ::sort(values.data(), values.data() + values.size(), std::less<int>{});
            ASSERT_EQ(values, expected);
        }
    }
}

TEST(QuickSort, LargeArrayWithDuplicates) {
    std::vector<int> values(100'000);
    std::mt19937 generator(12345);
    std::uniform_int_distribution<int> distribution(-500, 500);
    std::generate(values.begin(), values.end(), [&] { return distribution(generator); });
    auto expected = values;
    std::sort(expected.begin(), expected.end());

    ::sort(values.data(), values.data() + values.size(), std::less<int>{});
    EXPECT_EQ(values, expected);
}

TEST(QuickSort, StringsWithCapturedComparator) {
    std::vector<std::string> values{""};
    for (int i = 0; i < 2 * quick_sort_detail::insertionThreshold; ++i) {
        values.push_back(std::string(i % 37, 'x') + std::to_string(i));
    }

    const bool longestFirst = true;
    auto compare = [longestFirst](const std::string& a, const std::string& b) {
        if (a.size() == b.size()) {
            return a < b;
        }
        return longestFirst ? a.size() > b.size() : a.size() < b.size();
    };
    auto expected = values;
    std::sort(expected.begin(), expected.end(), compare);

    ::sort(values.data(), values.data() + values.size(), compare);
    EXPECT_EQ(values, expected);
}

TEST(QuickSort, MoveOnlyElementsKeepTheirObjects) {
    std::vector<std::unique_ptr<int>> values;
    std::vector<int*> expected;
    const int length = 2 * quick_sort_detail::insertionThreshold;
    for (int i = length - 1; i >= 0; --i) {
        values.push_back(std::make_unique<int>(i));
        expected.push_back(values.back().get());
    }
    std::reverse(expected.begin(), expected.end());

    auto compare = [](const std::unique_ptr<int>& a, const std::unique_ptr<int>& b) {
        return *a < *b;
    };
    ::sort(values.data(), values.data() + values.size(), compare);

    for (std::size_t i = 0; i < values.size(); ++i) {
        ASSERT_TRUE(values[i]);
        EXPECT_EQ(values[i].get(), expected[i]);
        EXPECT_EQ(*values[i], static_cast<int>(i));
    }
}

} // namespace
