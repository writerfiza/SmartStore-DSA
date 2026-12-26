#pragma once
#include "Models.hpp"
#include <vector>
#include <cstddef>

// Linear search
inline int linearSearch(
    const std::vector<Locker>& lockers, int size
) {
    for (int i = 0; i < static_cast<int>(lockers.size()); i++) {
        if (lockers[i].size == size &&
            lockers[i].status == "Available")
            return i;
    }

    return -1;
}

// Binary search
inline int binarySearch(
    const std::vector<Student>& students,
    const std::string& id
) {
    int low = 0;
    int high = static_cast<int>(students.size()) - 1;

    while (low <= high) {
        int mid = low + (high - low) / 2;

        if (students[mid].id == id)
            return mid;

        if (students[mid].id < id)
            low = mid + 1;
        else
            high = mid - 1;
    }

    return -1;
}

// Merge sort
template<class T, class Compare>
void mergeSort(std::vector<T>& data, Compare before) {
    if (data.size() <= 1)
        return;

    auto middle = data.begin() + data.size() / 2;

    std::vector<T> left(data.begin(), middle);
    std::vector<T> right(middle, data.end());

    mergeSort(left, before);
    mergeSort(right, before);

    std::size_t i = 0, j = 0, k = 0;

    while (i < left.size() && j < right.size()) {
        if (before(right[j], left[i]))
            data[k++] = right[j++];
        else
            data[k++] = left[i++];
    }

    while (i < left.size())
        data[k++] = left[i++];

    while (j < right.size())
        data[k++] = right[j++];
}