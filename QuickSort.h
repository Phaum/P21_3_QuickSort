#ifndef LAB3_QUICK_SORT_H
#define LAB3_QUICK_SORT_H

#include <cstddef>
#include <memory>
#include <utility>

namespace quick_sort_detail {

inline constexpr std::ptrdiff_t insertionThreshold = 40;
inline constexpr bool useFinalInsertion = false;

template<typename T>
void moveSwap(T& a, T& b) {
    if (std::addressof(a) != std::addressof(b)) {
        T temporary = std::move(a);
        a = std::move(b);
        b = std::move(temporary);
    }
}

template<typename T, typename Compare>
T* medianOfThree(T* a, T* b, T* c, Compare& comp) {
    if (comp(*b, *a)) {
        moveSwap(a, b);
    }
    if (comp(*c, *b)) {
        moveSwap(b, c);
    }
    if (comp(*b, *a)) {
        moveSwap(a, b);
    }
    return b;
}


template<typename T, typename Compare>
T* partition(T* first, T* last, Compare& comp) {
    T* middle = first + (last - first - 1) / 2;
    T* pivot = medianOfThree(first, middle, last - 1, comp);
    T* left = first;
    T* right = last - 1;
    for (;;) {
        while (comp(*left, *pivot)) {
            ++left;
        }
        while (comp(*pivot, *right)) {
            --right;
        }
        if (left >= right) {
            return right + 1;
        }
        moveSwap(*left, *right);
        if (pivot == left) {
            pivot = right;
        } else if (pivot == right) {
            pivot = left;
        }
        ++left;
        --right;
    }
}

template<typename T, typename Compare>
void insertionSort(T* first, T* last, Compare& comp) {
    if (first == last) {
        return;
    }
    for (T* current = first + 1; current != last; ++current) {
        if (!comp(*current, *(current - 1))) {
            continue;
        }
        T value = std::move(*current);
        T* position = current;
        do {
            *position = std::move(*(position - 1));
            --position;
        } while (position != first && comp(value, *(position - 1)));
        *position = std::move(value);
    }
}

template<std::ptrdiff_t threshold, bool sortLeaves = true, typename T, typename Compare>
void quickSort(T* first, T* last, Compare& comp) {
    static_assert(threshold >= 1);
    while (first != last && last - first > threshold) {
        T* cut = quick_sort_detail::partition(first, last, comp);
        if (cut - first < last - cut) {
            quickSort<threshold, sortLeaves>(first, cut, comp);
            first = cut;
        } else {
            quickSort<threshold, sortLeaves>(cut, last, comp);
            last = cut;
        }
    }
    if constexpr (sortLeaves && threshold > 1) {
        insertionSort(first, last, comp);
    }
}

template<std::ptrdiff_t threshold, typename T, typename Compare>
void quickSortFinal(T* first, T* last, Compare& comp) {
    quickSort<threshold, false>(first, last, comp);
    if constexpr (threshold > 1) {
        insertionSort(first, last, comp);
    }
}

} // namespace quick_sort_detail

template<typename T, typename Compare>
void sort(T* first, T* last, Compare comp) {
    constexpr auto k = quick_sort_detail::insertionThreshold;
    if constexpr (quick_sort_detail::useFinalInsertion) {
        quick_sort_detail::quickSortFinal<k>(first, last, comp);
    } else {
        quick_sort_detail::quickSort<k>(first, last, comp);
    }
}

#endif
