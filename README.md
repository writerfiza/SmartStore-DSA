# SmartStore

## Smart Shared Physical Storage and Access Management System

SmartStore is a C++ based storage management system designed
to help university students temporarily store heavy, delicate,
bulky or inconvenient belongings in shared storage compartments.

## Project Features

- Student registration
- Automatic locker allocation
- Priority-based requests
- Waiting queue management
- PIN-based access verification
- Item storage and retrieval
- Access history
- Searching and sorting
- Graphical User Interface (GUI)
- File handling for permanent record storage

## How the System Works

1. The student registers using their name and registration ID.
2. The student requests a locker by entering item details,
   required size, priority and expected storage duration.
3. The system searches for a suitable available locker.
4. If a locker is available, it is reserved and an access PIN
   is generated.
5. If no suitable locker is available, the request is added
   to the waiting queue or priority queue.
6. The student verifies the PIN to store or retrieve the item.
7. After retrieval, the locker becomes available and is
   automatically assigned to the next eligible waiting student.
8. All storage and retrieval activities are recorded.

## Data Structures and Algorithms

| Data Structure | Purpose |
|---|---|
| Vector | Stores locker and student information |
| Binary Min-Heap | Manages high-priority requests |
| FIFO Queue | Manages normal waiting requests |
| Linked List | Maintains access history |
| Linear Search | Finds available lockers |
| Binary Search | Searches student records |
| Merge Sort | Sorts records |

The priority queue is manually implemented using a binary
min-heap without using std::priority_queue.

Requests with equal priority are processed according to
their arrival order.

## Development Approach

The project is divided into separate modules to make the
code organized, reusable and easier to maintain.

- C++ is used to implement the main system logic.
- Data structures and algorithms are implemented manually.
- File handling is used to save and load records.
- Qt Widgets is used to develop the graphical interface.
- The GUI connects directly to the C++ management system.
- Test cases are used to verify the system's functionality.
- GitHub is used for version control and project submission.

## Project Structure

SmartStore/
- src/
  - Models.hpp
  - PriorityHeap.hpp
  - LinkedStructures.hpp
  - Algorithms.hpp
  - SmartStore.hpp
  - SmartStore.cpp
  - main.cpp
- tests/
  - test_dsa.cpp
- CMakeLists.txt
- README.md
- .gitignore

## Technologies Used

- C++
- Qt Widgets
- VS Code
- CMake
- Git and GitHub

## Expected Outcome

An organized and efficient storage management system that
demonstrates the practical application of data structures
and algorithms through a graphical desktop application.

## Project Status

Under development.

## Author

Fiza Batool

Data Structures and Algorithms Project