#pragma once

#include "Models.hpp"
#include "PriorityHeap.hpp"
#include "LinkedStructures.hpp"
#include "Algorithms.hpp"
#include <random>

class SmartStore {
private:

    std::vector<Student> students;

    std::vector<Locker> lockers = {
        {1, 1}, {2, 1},
        {3, 2}, {4, 2},
        {5, 3}, {6, 3}
    };

    WaitingQueue queues[3];
    PriorityHeap heaps[3];
    HistoryList history;

    long long nextSequence = 1;

    std::mt19937 rng{std::random_device{}()};

    void log(const Request& r, int locker,
             const std::string& action);

    void reserve(Locker& l, const Request& r);
    void release(Locker& l);

public:

    Result registerStudent(
        std::string id,
        std::string name
    );

    Result deleteStudent(std::string id);

    Result resetPin(
        std::string student,
        int locker
    );

    Result requestLocker(
        std::string student,
        std::string item,
        int size,
        int priority,
        int hours
    );

    Result access(
        std::string student,
        int locker,
        std::string pin,
        std::string action
    );

    const Student* searchStudent(
        const std::string& id
    ) const;

    const std::vector<Student>& getStudents() const {
        return students;
    }

    const std::vector<Locker>& getLockers() const {
        return lockers;
    }

    std::vector<Request> getWaiting() const;

    std::vector<Event> getHistory(int sortBy = 0) const;

    void save(const std::string& path) const;
    void load(const std::string& path);
};