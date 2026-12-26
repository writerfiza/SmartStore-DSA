#pragma once
#include <string>

struct Student {
    std::string id, name;
};

struct Request {
    std::string studentId, item;
    int size = 1;
    int priority = 3;
    int hours = 1;
    long long sequence = 0;
};

struct Locker {
    int id, size;
    std::string status = "Available";
    Request request;
    std::string pin;
    long long reservedAt = 0, dueAt = 0;

    Locker(int id, int size) : id(id), size(size) {}
};

struct Event {
    std::string studentId, item, action;
    int lockerId;
    long long time;
};

struct Result {
    bool ok;
    std::string message;
    int lockerId = 0;
};

inline std::string sizeName(int size) {
    if (size == 1) return "Small";
    if (size == 2) return "Medium";
    return "Large";
}