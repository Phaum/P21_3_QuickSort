#include "QuickSort.h"

#include <functional>
#include <iostream>
#include <iterator>

int main() {
    int values[] = {7, 2, 9, 4, 1, 6, 4};
    std::cout << "Before:";
    for (int value : values) {
        std::cout << ' ' << value;
    }
    std::cout << '\n';
    ::sort(std::begin(values), std::end(values), std::less<int>{});
    std::cout << "After: ";
    for (int value : values) {
        std::cout << ' ' << value;
    }
    std::cout << '\n';
}
