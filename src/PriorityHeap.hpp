#pragma once
#include "Models.hpp"
#include <vector>
#include <utility>
#include <stdexcept>

class PriorityHeap {
private:
    std::vector<Request> heap;

    bool higher(const Request& a, const Request& b) const {
        if (a.priority != b.priority)
            return a.priority < b.priority;

        return a.sequence < b.sequence;
    }

    void heapifyUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;

            if (!higher(heap[i], heap[parent]))
                break;

            std::swap(heap[i], heap[parent]);
            i = parent;
        }
    }

    void heapifyDown(int i) {
        int n = static_cast<int>(heap.size());

        while (true) {
            int smallest = i;
            int left = 2 * i + 1;
            int right = 2 * i + 2;

            if (left < n && higher(heap[left], heap[smallest]))
                smallest = left;

            if (right < n && higher(heap[right], heap[smallest]))
                smallest = right;

            if (smallest == i)
                break;

            std::swap(heap[i], heap[smallest]);
            i = smallest;
        }
    }

public:
    bool empty() const {
        return heap.empty();
    }

    Request peek() const {
        if (empty())
            throw std::runtime_error("Empty heap");

        return heap[0];
    }

    void push(Request r) {
        heap.push_back(r);
        heapifyUp(static_cast<int>(heap.size()) - 1);
    }

    Request pop() {
        Request top = peek();

        heap[0] = heap.back();
        heap.pop_back();

        if (!empty())
            heapifyDown(0);

        return top;
    }

    std::vector<Request> records() const {
        PriorityHeap copy = *this;
        std::vector<Request> result;

        while (!copy.empty())
            result.push_back(copy.pop());

        return result;
    }
};