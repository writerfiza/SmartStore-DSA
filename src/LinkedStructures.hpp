#pragma once
#include "Models.hpp"
#include <vector>
#include <stdexcept>

class WaitingQueue {
private:
    struct Node {
        Request data;
        Node* next = nullptr;

        Node(Request r) : data(r) {}
    };

    Node* front = nullptr;
    Node* rear = nullptr;

public:
    WaitingQueue() = default;

    WaitingQueue(const WaitingQueue&) = delete;
    WaitingQueue& operator=(const WaitingQueue&) = delete;

    bool empty() const {
        return front == nullptr;
    }

    void enqueue(Request r) {
        Node* node = new Node(r);

        if (!rear) {
            front = rear = node;
        } else {
            rear->next = node;
            rear = node;
        }
    }

    Request dequeue() {
        if (empty())
            throw std::runtime_error("Empty queue");

        Node* old = front;
        Request r = old->data;

        front = front->next;

        if (!front)
            rear = nullptr;

        delete old;
        return r;
    }

    std::vector<Request> records() const {
        std::vector<Request> result;

        for (Node* p = front; p; p = p->next)
            result.push_back(p->data);

        return result;
    }

    ~WaitingQueue() {
        while (front) {
            Node* old = front;
            front = front->next;
            delete old;
        }
    }
};

class HistoryList {
private:
    struct Node {
        Event data;
        Node* next = nullptr;

        Node(Event e) : data(e) {}
    };

    Node* head = nullptr;
    Node* tail = nullptr;

public:
    HistoryList() = default;

    HistoryList(const HistoryList&) = delete;
    HistoryList& operator=(const HistoryList&) = delete;

    void append(Event e) {
        Node* node = new Node(e);

        if (!head) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }

    std::vector<Event> records() const {
        std::vector<Event> result;

        for (Node* p = head; p; p = p->next)
            result.push_back(p->data);

        return result;
    }

    ~HistoryList() {
        while (head) {
            Node* old = head;
            head = head->next;
            delete old;
        }
    }
};