#include "SmartStore.hpp"
#include <ctime>
#include <fstream>
#include <iomanip>
#include <filesystem>
#include <stdexcept>

using namespace std;

static long long now() {
    return static_cast<long long>(time(nullptr));
}

static bool validSize(int size) {
    return size >= 1 && size <= 3;
}

static bool idBefore(const Student& a, const Student& b) {
    return a.id < b.id;
}

// History
void SmartStore::log(
    const Request& r, int locker, const string& action
) {
    history.append({
        r.studentId, r.item, action, locker, now()
    });
}

// Reserve locker
void SmartStore::reserve(Locker& l, const Request& r) {
    l.status = "Reserved";
    l.request = r;

    l.pin = to_string(
        uniform_int_distribution<int>(100000, 999999)(rng)
    );

    l.reservedAt = now();
    l.dueAt = l.reservedAt + r.hours * 3600LL;

    log(r, l.id, "Reserved");
}

// Release and reallocate locker
void SmartStore::release(Locker& l) {
    l.status = "Available";
    l.request = Request{};
    l.pin.clear();
    l.reservedAt = l.dueAt = 0;

    int i = l.size - 1;

    if (!heaps[i].empty())
        reserve(l, heaps[i].pop());

    else if (!queues[i].empty())
        reserve(l, queues[i].dequeue());
}

// Search student
const Student* SmartStore::searchStudent(
    const string& id
) const {
    int i = binarySearch(students, id);

    return i == -1 ? nullptr : &students[i];
}

// Registration
Result SmartStore::registerStudent(string id, string name) {
    if (id.empty() || name.empty() ||
        id.size() > 50 || name.size() > 100 ||
        id.find_first_of("\r\n") != string::npos ||
        name.find_first_of("\r\n") != string::npos)
        return {false, "Invalid student details"};

    if (searchStudent(id))
        return {false, "Student already registered"};

    students.push_back({id, name});
    mergeSort(students, idBefore);

    return {true, "Student registered successfully"};
}

// Locker request
Result SmartStore::requestLocker(
    string student, string item,
    int size, int priority, int hours
) {
    if (!searchStudent(student))
        return {false, "Register the student first"};

    if (item.empty() || item.size() > 200 ||
        item.find_first_of("\r\n") != string::npos ||
        !validSize(size) ||
        priority < 1 || priority > 3 ||
        hours < 1 || hours > 168)
        return {false, "Invalid request"};

    Request r{
        student, item, size, priority, hours, nextSequence++
    };

    int i = linearSearch(lockers, size);

    if (i != -1) {
        reserve(lockers[i], r);

        return {true, "Locker reserved", lockers[i].id};
    }

    if (priority < 3)
        heaps[size - 1].push(r);
    else
        queues[size - 1].enqueue(r);

    log(r, 0, "Waiting");

    return {true, "Added to waiting list"};
}

// Store, retrieve and cancel
Result SmartStore::access(
    string student, int id, string pin, string action
) {
    if (id < 1 || id > static_cast<int>(lockers.size()))
        return {false, "Invalid locker"};

    if (action != "store" &&
        action != "retrieve" &&
        action != "cancel")
        return {false, "Invalid action"};

    Locker& l = lockers[id - 1];

    string required =
        action == "retrieve" ? "Occupied" : "Reserved";

    if (l.status != required ||
        l.request.studentId != student ||
        l.pin != pin)
        return {false, "Access denied"};

    if (action == "store") {
        l.status = "Occupied";
        log(l.request, id, "Stored");

        return {true, "Item stored", id};
    }

    log(l.request, id,
        action == "retrieve" ? "Retrieved" : "Cancelled");

    release(l);

    string message =
        action == "retrieve"
        ? "Item retrieved"
        : "Reservation cancelled";

    if (l.status == "Reserved")
        message += "; next eligible request assigned";

    return {true, message, id};
}

// Display waiting requests
vector<Request> SmartStore::getWaiting() const {
    vector<Request> result;

    for (int i = 0; i < 3; i++) {
        for (const auto& r : heaps[i].records())
            result.push_back(r);

        for (const auto& r : queues[i].records())
            result.push_back(r);
    }

    return result;
}

// Sort history
vector<Event> SmartStore::getHistory(int sortBy) const {
    auto records = history.records();

    mergeSort(records, [sortBy](const Event& a, const Event& b) {
        if (sortBy == 1)
            return a.studentId < b.studentId;

        if (sortBy == 2)
            return a.lockerId < b.lockerId;

        return a.time < b.time;
    });

    return records;
}

// File handling functions
static void writeRequest(ostream& out, const Request& r) {
    out << quoted(r.studentId) << ' '
        << quoted(r.item) << ' '
        << r.size << ' '
        << r.priority << ' '
        << r.hours << ' '
        << r.sequence << '\n';
}

static Request readRequest(istream& in) {
    Request r;

    if (!(in >> quoted(r.studentId) >> quoted(r.item) >>
          r.size >> r.priority >> r.hours >> r.sequence) ||
        !validSize(r.size) ||
        r.priority < 1 || r.priority > 3 ||
        r.hours < 1 || r.hours > 168)
        throw runtime_error("Invalid saved request");

    return r;
}

static int readCount(istream& in) {
    int n;

    if (!(in >> n) || n < 0 || n > 1000000)
        throw runtime_error("Invalid saved count");

    return n;
}

// Save records
void SmartStore::save(const string& path) const {
    string temporary = path + ".tmp";
    ofstream out(temporary);

    if (!out)
        throw runtime_error("Cannot open data file");

    out << "SMARTSTORE_GUI1\n" << nextSequence << '\n';
    out << students.size() << '\n';

    for (const auto& s : students)
        out << quoted(s.id) << ' ' << quoted(s.name) << '\n';

    for (const auto& l : lockers) {
        out << quoted(l.status) << ' ' << quoted(l.pin) << ' '
            << l.reservedAt << ' ' << l.dueAt << '\n';

        writeRequest(out, l.request);
    }

    auto pending = getWaiting();
    out << pending.size() << '\n';

    for (const auto& r : pending)
        writeRequest(out, r);

    auto events = history.records();
    out << events.size() << '\n';

    for (const auto& e : events)
        out << quoted(e.studentId) << ' '
            << quoted(e.item) << ' '
            << quoted(e.action) << ' '
            << e.lockerId << ' ' << e.time << '\n';

    out.close();

    if (!out)
        throw runtime_error("Cannot write data file");

    filesystem::rename(temporary, path);
}

// Load saved records
void SmartStore::load(const string& path) {
    if (!filesystem::exists(path))
        return;

    ifstream in(path);
    string version;

    if (!(in >> version >> nextSequence) ||
        version != "SMARTSTORE_GUI1" ||
        nextSequence < 1)
        throw runtime_error("Invalid state file");

    int n = readCount(in);

    for (int i = 0; i < n; i++) {
        Student s;

        if (!(in >> quoted(s.id) >> quoted(s.name)))
            throw runtime_error("Invalid student data");

        students.push_back(s);
    }

    mergeSort(students, idBefore);

    for (auto& l : lockers) {
        if (!(in >> quoted(l.status) >> quoted(l.pin) >>
              l.reservedAt >> l.dueAt) ||
            (l.status != "Available" &&
             l.status != "Reserved" &&
             l.status != "Occupied"))
            throw runtime_error("Invalid locker data");

        l.request = readRequest(in);
    }

    n = readCount(in);

    for (int i = 0; i < n; i++) {
        Request r = readRequest(in);

        if (r.priority < 3)
            heaps[r.size - 1].push(r);
        else
            queues[r.size - 1].enqueue(r);
    }

    n = readCount(in);

    for (int i = 0; i < n; i++) {
        Event e;

        if (!(in >> quoted(e.studentId) >>
              quoted(e.item) >> quoted(e.action) >>
              e.lockerId >> e.time))
            throw runtime_error("Invalid history data");

        history.append(e);
    }
}
Result SmartStore::deleteStudent(std::string id) {

    Result result{};

    result.ok = false;
    result.lockerId = 0;

    for (auto it = students.begin();
         it != students.end();
         ++it) {

        if (it->id != id)
            continue;

        // Check whether student has an assigned locker
        for (const auto& locker : lockers) {

            if (locker.status != "Available" &&
                locker.request.studentId == id) {

                result.message =
                    "Cannot delete: Student has an assigned locker.";

                return result;
            }
        }

        // Check whether student has a pending request
        for (const auto& request : getWaiting()) {

            if (request.studentId == id) {

                result.message =
                    "Cannot delete: Student has a pending request.";

                return result;
            }
        }

        // Delete student from the vector
        students.erase(it);

        result.ok = true;

        result.message =
            "Student deleted successfully.";

        return result;
    }

    result.message = "Student not found.";

    return result;
}
Result SmartStore::resetPin(
    std::string student,
    int locker
) {

    Result result{};

    result.ok = false;
    result.lockerId = 0;

    for (auto& l : lockers) {

        if (l.id != locker)
            continue;

        if (l.status == "Available") {

            result.message =
                "This locker is not assigned.";

            return result;
        }

        if (l.request.studentId != student) {

            result.message =
                "This locker does not belong to this student.";

            return result;
        }

        std::uniform_int_distribution<int> dist(
            100000, 999999
        );

        std::string newPin;

        // Ensure the new PIN differs from the old PIN
        do {
            newPin = std::to_string(dist(rng));
        }
        while (newPin == l.pin);

        l.pin = newPin;

        // Record the PIN reset in history
        log(l.request, l.id, "PINReset");

        result.ok = true;
        result.lockerId = l.id;
        result.message = "PIN reset successfully.";

        return result;
    }

    result.message = "Invalid locker number.";

    return result;
}