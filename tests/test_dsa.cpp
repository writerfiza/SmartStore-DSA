#include "SmartStore.hpp"
#include <iostream>
#include <stdexcept>
#include <filesystem>

void check(bool condition, const char* label) {
    if (!condition)
        throw std::runtime_error(label);
}

int main() {
    PriorityHeap heap;

    heap.push({"A", "Item", 2, 2, 1, 1});
    heap.push({"B", "Item", 2, 1, 1, 2});
    heap.push({"C", "Item", 2, 1, 1, 3});

    check(heap.pop().studentId == "B", "Heap priority");
    check(heap.pop().studentId == "C", "Heap tie-break");
    check(heap.pop().studentId == "A", "Heap final item");

    WaitingQueue queue;

    queue.enqueue({"A", "Bag", 2, 3, 1, 4});
    queue.enqueue({"B", "Bag", 2, 3, 1, 5});

    check(queue.dequeue().studentId == "A", "FIFO first");
    check(queue.dequeue().studentId == "B", "FIFO second");

    SmartStore store;

    for (auto id : {"S1", "S2", "S3", "S4", "S5"})
        check(store.registerStudent(id, id).ok, "Registration");

    check(store.requestLocker("S1", "Bag", 2, 3, 2).lockerId == 3,
          "Allocation");

    check(store.requestLocker("S2", "Book", 2, 3, 2).lockerId == 4,
          "Allocation 2");

    check(store.requestLocker("S3", "Bag", 2, 3, 2).lockerId == 0,
          "FIFO waiting");

    check(store.requestLocker("S4", "Lab", 2, 1, 2).lockerId == 0,
          "Urgent waiting");

    check(store.requestLocker("S5", "Lab", 2, 1, 2).lockerId == 0,
          "Urgent tie");

    auto waiting = store.getWaiting();

    check(waiting.size() == 3, "Waiting count");
    check(waiting[0].studentId == "S4", "Priority order");
    check(waiting[1].studentId == "S5", "Priority tie");
    check(waiting[2].studentId == "S3", "Normal order");

    std::string path = (
        std::filesystem::temp_directory_path() /
        ("smartstore_test_" +
         std::to_string(std::random_device{}()) + ".txt")
    ).string();

    store.save(path);

    SmartStore loaded;
    loaded.load(path);

    std::filesystem::remove(path);

    check(loaded.searchStudent("S4") != nullptr,
          "Binary search and loading");

    std::string pin = loaded.getLockers()[2].pin;

    check(!loaded.access("S1", 3, "wrong", "store").ok,
          "Wrong PIN");

    check(loaded.access("S1", 3, pin, "store").ok,
          "Store");

    check(loaded.access("S1", 3, pin, "retrieve").ok,
          "Retrieve");

    check(loaded.getLockers()[2].request.studentId == "S4",
          "Automatic reassignment");

    auto history = loaded.getHistory(1);

    for (std::size_t i = 1; i < history.size(); i++)
        check(history[i - 1].studentId <= history[i].studentId,
              "Merge sort");

    std::cout << "All DSA and workflow tests passed.\n";
}