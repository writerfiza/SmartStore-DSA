# SmartStore - Campus Storage Management System

## Introduction

SmartStore is a campus storage management system developed
using C++ and Data Structures and Algorithms (DSA).

It allows students to register, request lockers, store and
retrieve belongings, and manage their locker reservations.

A graphical user interface (GUI) is developed using the
Win32 API to make the system easier to use.

## Teacher's Condition

The project was approved with the condition that the priority
queue must be implemented using our own heap and that the
C++ DSA implementation is the main assessed portion.

Therefore, SmartStore uses a custom binary min-heap instead
of the built-in STL priority_queue.

The GUI is used to demonstrate the functionality of the
underlying C++ data structures and algorithms.

## Features

- Student registration
- Registered students list
- Student searching by ID
- Student deletion with confirmation
- Selection of registered students
- Automatic locker allocation
- Small, medium and large lockers
- Urgent, high and normal priority requests
- Priority-based waiting list
- FIFO waiting queue
- Automatic locker reallocation
- Color-coded locker dashboard
- Storage duration and expected retrieval time
- Automatic six-digit access PIN generation
- PIN verification
- PIN viewing and reset
- Item storage and retrieval
- Reservation cancellation
- Transaction history
- History sorting
- Automatic data saving and loading
- Resizable graphical user interface

## Data Structures and Algorithms

| Data Structure / Algorithm | Purpose |
|---|---|
| Custom Binary Min-Heap | Handles urgent and high-priority requests |
| FIFO Queue | Handles normal-priority requests |
| Linked List | Maintains transaction history |
| Vector | Stores student and locker records |
| Linear Search | Finds available lockers |
| Binary Search | Searches registered students |
| Merge Sort | Sorts students and transaction history |

## How the System Works

1. A student is registered using their ID and name.
2. The student requests a locker according to the item size,
   priority and required storage duration.
3. If a suitable locker is available, it is reserved.
4. A six-digit access PIN is generated.
5. If no locker is available, the request enters the
   appropriate waiting structure.
6. The student uses the assigned PIN to store or retrieve
   their belongings.
7. When a locker becomes available, the next eligible
   request is automatically assigned.
8. All transactions and records are saved for future use.

## Priority Management

SmartStore contains six lockers:

- 2 Small lockers
- 2 Medium lockers
- 2 Large lockers

The request priorities are:

| Priority | Level |
|---|---|
| 1 | Urgent |
| 2 | High |
| 3 | Normal |

Urgent and high-priority waiting requests are managed
using a custom min-heap.

Requests with equal priority are handled according to
their arrival order.

Normal-priority requests are managed using a FIFO queue.

## Locker Status

| Color | Status |
|---|---|
| Green | Available |
| Yellow | Reserved |
| Red | Occupied |

## PIN Management

A unique access PIN is generated for each locker reservation
using random six-digit numbers.

If a student forgets their PIN, the operator can view or
reset it after verifying the student's identity.

Resetting the PIN invalidates the previous PIN.

This project demonstrates PIN verification in an
operator-managed academic prototype.

## Student Management

The system displays registered students along with their
assigned lockers and current status.

Students can be searched, selected or deleted.

A student cannot be deleted if they have an assigned
locker or a pending storage request.

## Tools and Technologies

- C++17
- Win32 API
- Visual Studio Code
- MinGW-w64
- CMake and Ninja
- Git and GitHub

## Project Structure

```text
SmartStore/
|
|-- src/
|   |-- Models.hpp
|   |-- PriorityHeap.hpp
|   |-- LinkedStructures.hpp
|   |-- Algorithms.hpp
|   |-- SmartStore.hpp
|   |-- SmartStore.cpp
|   |-- main.cpp
|
|-- tests/
|   |-- test_dsa.cpp
|
|-- CMakeLists.txt
|-- README.md
|-- .gitignore
```

## Development Process

I developed the C++ backend first by implementing the
required data structures and algorithms.

After completing the locker allocation system, priority
management, searching, sorting and file handling, I tested
the DSA functionality.

I then developed the graphical user interface using the
Win32 API and connected it to the C++ backend.

Additional features such as student deletion, PIN reset
and responsive window resizing were added to improve
usability.

## How to Run

Open the project folder in Visual Studio Code.

Compile the application using:

```powershell
g++ -std=c++17 -Isrc src/SmartStore.cpp src/main.cpp -o SmartStore.exe -mwindows -lcomctl32 -lgdi32 -luser32
```

Run the application:

```powershell
.\SmartStore.exe
```

The graphical application runs on Windows.

## Testing

Compile the DSA tests:

```powershell
g++ -std=c++17 -Isrc src/SmartStore.cpp tests/test_dsa.cpp -o dsa_tests.exe
```

Run the tests:

```powershell
.\dsa_tests.exe
```

The existing DSA test suite passed successfully.

## Screenshots

### Registered Students
![Students](screenshots/students.png)

### Request Storage
![Request](screenshots/request.png)

### Locker Access
![Access](screenshots/access.png)

### Waiting List and History
![History](screenshots/history.png)



## Project Objective

The main objective of SmartStore is to demonstrate the
practical application of data structures and algorithms
in solving a real-world campus storage management problem.

## Developer

Fiza Batool

Data Structures and Algorithms Project