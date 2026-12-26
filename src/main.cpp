#define UNICODE
#define _UNICODE
#define NOMINMAX

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <ctime>
#include <cwchar>
#include <stdexcept>
#include <algorithm>

#include "SmartStore.hpp"

using namespace std;

enum {
    NAV_REGISTER = 100,
    NAV_REQUEST,
    NAV_ACCESS,
    NAV_REPORTS,

    BTN_REGISTER = 200,
    BTN_REQUEST,
    BTN_STORE,
    BTN_RETRIEVE,
    BTN_CANCEL,
    BTN_ASSIGNMENTS,
    BTN_SEARCH,
    SORT_HISTORY,
    BTN_REQUEST_SELECTED,
    BTN_ACCESS_SELECTED,
    BTN_DELETE_STUDENT,
    BTN_RESET_PIN,

    CARD_BASE = 300
};

class MainWindow {
private:

    SmartStore store;

    HWND window = nullptr;
    HINSTANCE instance;

    const string path = "smartstore_data.txt";

    static constexpr int BASE_WIDTH = 1000;
    static constexpr int BASE_HEIGHT = 670;

    HFONT font;
    HFONT titleFont;
    HFONT cardFont;
    HBRUSH background;

    HWND cards[6];
    HWND statistics;

    vector<HWND> pages[4];

    HWND regId, regName;
    HWND reqId, reqItem;
    HWND reqSize, reqPriority, reqHours;
    HWND accessId, accessLocker, accessPin;
    HWND searchId, searchResult;

    HWND studentTable;
    HWND waitingTable, historyTable, sortBox;

    struct LayoutControl {
        HWND handle;
        int x, y, width, height;
    };

    struct TableLayout {
        HWND handle;
        vector<int> widths;
    };

    vector<LayoutControl> layoutControls;
    vector<TableLayout> tableLayouts;

    bool layoutReady = false;

    // STRING CONVERSION

    static wstring wide(const string& s) {

        if (s.empty())
            return L"";

        int n = MultiByteToWideChar(
            CP_UTF8, 0, s.data(),
            static_cast<int>(s.size()),
            nullptr, 0
        );

        wstring result(n, L'\0');

        MultiByteToWideChar(
            CP_UTF8, 0, s.data(),
            static_cast<int>(s.size()),
            result.data(), n
        );

        return result;
    }

    static string utf8(const wstring& s) {

        if (s.empty())
            return "";

        int n = WideCharToMultiByte(
            CP_UTF8, 0, s.data(),
            static_cast<int>(s.size()),
            nullptr, 0, nullptr, nullptr
        );

        string result(n, '\0');

        WideCharToMultiByte(
            CP_UTF8, 0, s.data(),
            static_cast<int>(s.size()),
            result.data(), n,
            nullptr, nullptr
        );

        return result;
    }

    static wstring text(HWND field) {

        int n = GetWindowTextLengthW(field);

        wstring s(n + 1, L'\0');

        int copied = GetWindowTextW(
            field, s.data(), n + 1
        );

        s.resize(copied);

        size_t first = s.find_first_not_of(
            L" \t\r\n"
        );

        if (first == wstring::npos)
            return L"";

        size_t last = s.find_last_not_of(
            L" \t\r\n"
        );

        return s.substr(first, last - first + 1);
    }

    static string value(HWND field) {
        return utf8(text(field));
    }

    static int number(HWND field) {

        wstring s = text(field);

        size_t used = 0;
        int n;

        try {
            n = stoi(s, &used);
        }
        catch (...) {
            throw runtime_error(
                "Enter a valid whole number."
            );
        }

        if (used != s.size())
            throw runtime_error(
                "Enter a valid whole number."
            );

        return n;
    }

    static wstring date(long long timestamp) {

        if (timestamp <= 0)
            return L"-";

        time_t t = static_cast<time_t>(timestamp);
        tm* local = localtime(&t);

        if (!local)
            return L"-";

        wchar_t buffer[64] = {};

        if (std::wcsftime(
            buffer, 64,
            L"%d %b %Y, %H:%M", local
        ) == 0)
            return L"-";

        return buffer;
    }

    void message(
        const wstring& msg,
        UINT iconType = MB_ICONINFORMATION
    ) {

        MessageBoxW(
            window, msg.c_str(),
            L"SmartStore",
            MB_OK | iconType
        );
    }

    // CREATE GUI CONTROLS

    HWND control(
        const wchar_t* type,
        const wchar_t* title,
        DWORD style,
        int x, int y, int w, int h,
        int id = 0,
        int page = -1,
        DWORD extended = 0
    ) {

        HWND c = CreateWindowExW(
            extended, type, title,
            WS_CHILD | WS_VISIBLE | style,
            x, y, w, h,
            window,
            reinterpret_cast<HMENU>(
                static_cast<INT_PTR>(id)
            ),
            instance, nullptr
        );

        if (!c)
            throw runtime_error(
                "Could not create GUI control."
            );

        SendMessageW(
            c, WM_SETFONT,
            reinterpret_cast<WPARAM>(font),
            TRUE
        );

        if (page >= 0)
            pages[page].push_back(c);

        layoutControls.push_back({
            c, x, y, w, h
        });

        return c;
    }

    void label(
        const wchar_t* name,
        int x, int y, int w, int page
    ) {

        control(
            L"STATIC", name, SS_LEFT,
            x, y, w, 24, 0, page
        );
    }

    HWND edit(
        int x, int y, int w,
        int page, DWORD extra = 0
    ) {

        return control(
            L"EDIT", L"",
            WS_TABSTOP | ES_AUTOHSCROLL | extra,
            x, y, w, 30, 0, page,
            WS_EX_CLIENTEDGE
        );
    }

    HWND combo(
        int x, int y, int w,
        int page, int id = 0
    ) {

        return control(
            L"COMBOBOX", L"",
            CBS_DROPDOWNLIST |
            WS_VSCROLL | WS_TABSTOP,
            x, y, w, 150, id, page
        );
    }

    void addOption(HWND box, const wchar_t* item) {

        SendMessageW(
            box, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(item)
        );
    }

    void button(
        const wchar_t* name,
        int id, int x, int y, int w,
        int page = -1
    ) {

        control(
            L"BUTTON", name,
            BS_PUSHBUTTON | WS_TABSTOP,
            x, y, w, 35, id, page
        );
    }

    HWND makeTable(
        int x, int y, int w, int h,
        const vector<wstring>& columns,
        const vector<int>& widths,
        int page = 3
    ) {

        HWND table = control(
            WC_LISTVIEWW, L"",
            LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS | WS_TABSTOP,
            x, y, w, h, 0, page,
            WS_EX_CLIENTEDGE
        );

        ListView_SetExtendedListViewStyle(
            table,
            LVS_EX_FULLROWSELECT |
            LVS_EX_GRIDLINES
        );

        for (int i = 0;
             i < static_cast<int>(columns.size());
             i++) {

            LVCOLUMNW column{};

            column.mask = LVCF_TEXT | LVCF_WIDTH;

            column.pszText =
                const_cast<wchar_t*>(
                    columns[i].c_str()
                );

            column.cx = widths[i];

            ListView_InsertColumn(
                table, i, &column
            );
        }

        tableLayouts.push_back({
            table, widths
        });

        return table;
    }

    void tableRow(
        HWND table,
        const vector<wstring>& values
    ) {

        if (values.empty())
            return;

        LVITEMW item{};

        item.mask = LVIF_TEXT;
        item.iItem = ListView_GetItemCount(table);
        item.iSubItem = 0;

        item.pszText =
            const_cast<wchar_t*>(values[0].c_str());

        int row = ListView_InsertItem(table, &item);

        if (row < 0)
            return;

        for (int i = 1;
             i < static_cast<int>(values.size());
             i++) {

            ListView_SetItemText(
                table, row, i,
                const_cast<wchar_t*>(
                    values[i].c_str()
                )
            );
        }
    }

    // RESPONSIVE RESIZING

    void resizeControls() {

        if (!layoutReady)
            return;

        RECT client{};

        GetClientRect(window, &client);

        int width = client.right - client.left;
        int height = client.bottom - client.top;

        if (width <= 0 || height <= 0)
            return;

        for (const auto& c : layoutControls) {

            MoveWindow(
                c.handle,
                MulDiv(c.x, width, BASE_WIDTH),
                MulDiv(c.y, height, BASE_HEIGHT),
                MulDiv(c.width, width, BASE_WIDTH),
                MulDiv(c.height, height, BASE_HEIGHT),
                TRUE
            );
        }

        for (const auto& table : tableLayouts) {

            for (int i = 0;
                 i < static_cast<int>(
                     table.widths.size()
                 );
                 i++) {

                ListView_SetColumnWidth(
                    table.handle, i,
                    MulDiv(
                        table.widths[i],
                        width, BASE_WIDTH
                    )
                );
            }
        }

        InvalidateRect(window, nullptr, TRUE);
    }

    // STUDENTS PAGE

    void createRegisterPage() {

        label(L"Register a Student",
              24, 278, 350, 0);

        label(L"Student ID",
              24, 310, 105, 0);

        regId = edit(135, 305, 210, 0);

        label(L"Full Name",
              365, 310, 105, 0);

        regName = edit(475, 305, 275, 0);

        button(
            L"Register Student",
            BTN_REGISTER,
            765, 302, 203, 0
        );

        label(L"Search by ID",
              24, 355, 105, 0);

        searchId = edit(135, 350, 210, 0);

        button(
            L"Search", BTN_SEARCH,
            355, 347, 135, 0
        );

        searchResult = control(
            L"STATIC", L"", SS_LEFT,
            505, 355, 463, 25, 0, 0
        );

        label(L"Registered Students",
              24, 390, 350, 0);

        studentTable = makeTable(
            24, 415, 944, 175,
            {
                L"Student ID",
                L"Full Name",
                L"Locker Number(s)",
                L"Status"
            },
            {180, 290, 190, 260},
            0
        );

        button(
            L"Request for Selected Student",
            BTN_REQUEST_SELECTED,
            24, 600, 300, 0
        );

        button(
            L"Access Selected Student's Locker",
            BTN_ACCESS_SELECTED,
            340, 600, 320, 0
        );

        button(
            L"Delete Selected Student",
            BTN_DELETE_STUDENT,
            676, 600, 292, 0
        );
    }

    // REQUEST STORAGE PAGE

    void createRequestPage() {

        label(L"Request Storage",
              24, 278, 350, 1);

        label(L"Student ID",
              24, 320, 170, 1);

        reqId = edit(205, 315, 465, 1);

        label(L"Item Description",
              24, 365, 170, 1);

        reqItem = edit(205, 360, 465, 1);

        label(L"Compartment Size",
              24, 410, 170, 1);

        reqSize = combo(205, 405, 465, 1);

        addOption(reqSize, L"Small");
        addOption(reqSize, L"Medium");
        addOption(reqSize, L"Large");

        SendMessageW(
            reqSize, CB_SETCURSEL, 0, 0
        );

        label(L"Priority",
              24, 455, 170, 1);

        reqPriority = combo(205, 450, 465, 1);

        addOption(reqPriority, L"Urgent");
        addOption(reqPriority, L"High");
        addOption(reqPriority, L"Normal");

        SendMessageW(
            reqPriority, CB_SETCURSEL, 2, 0
        );

        label(L"Duration in Hours",
              24, 500, 170, 1);

        reqHours = edit(
            205, 495, 465, 1, ES_NUMBER
        );

        SetWindowTextW(reqHours, L"2");

        button(
            L"Request Locker",
            BTN_REQUEST,
            205, 550, 200, 1
        );

        label(
            L"Select a student from the Students page "
            L"to automatically fill their ID.",
            205, 605, 740, 1
        );
    }

    // LOCKER ACCESS PAGE

    void createAccessPage() {

        label(L"Locker Access",
              24, 278, 350, 2);

        label(L"Student ID",
              24, 320, 170, 2);

        accessId = edit(205, 315, 465, 2);

        label(L"Locker Number",
              24, 365, 170, 2);

        accessLocker = edit(
            205, 360, 465, 2, ES_NUMBER
        );

        label(L"Access PIN",
              24, 410, 170, 2);

        accessPin = edit(
            205, 405, 465, 2, ES_PASSWORD
        );

        SendMessageW(
            accessPin, EM_SETLIMITTEXT, 6, 0
        );

        button(
            L"Store Item",
            BTN_STORE,
            205, 460, 145, 2
        );

        button(
            L"Retrieve Item",
            BTN_RETRIEVE,
            360, 460, 145, 2
        );

        button(
            L"Cancel Reservation",
            BTN_CANCEL,
            515, 460, 175, 2
        );

        button(
            L"View Assigned Lockers and PIN",
            BTN_ASSIGNMENTS,
            205, 510, 325, 2
        );

        // New reset PIN button
        button(
            L"Reset PIN",
            BTN_RESET_PIN,
            545, 510, 180, 2
        );

        label(
            L"Forgot PIN? Ask the operator to verify "
            L"your identity and reset it.",
            205, 560, 740, 2
        );
    }

    // WAITING LIST AND HISTORY PAGE

    void createReportsPage() {

        label(
            L"Waiting List - Service Order by Size",
            24, 278, 700, 3
        );

        waitingTable = makeTable(
            24, 305, 944, 155,
            {
                L"Student ID",
                L"Item",
                L"Size",
                L"Priority"
            },
            {170, 350, 180, 200}
        );

        label(L"Access History",
              24, 478, 300, 3);

        sortBox = combo(
            690, 470, 278, 3, SORT_HISTORY
        );

        addOption(sortBox, L"Sort by Time");
        addOption(sortBox, L"Sort by Student ID");
        addOption(sortBox, L"Sort by Locker");

        SendMessageW(
            sortBox, CB_SETCURSEL, 0, 0
        );

        historyTable = makeTable(
            24, 510, 944, 135,
            {
                L"Time",
                L"Student ID",
                L"Item",
                L"Locker",
                L"Action"
            },
            {190, 150, 240, 90, 230}
        );
    }

    // PAGE NAVIGATION

    void showPage(int selected) {

        for (int i = 0; i < 4; i++) {

            for (HWND c : pages[i]) {

                ShowWindow(
                    c,
                    i == selected ? SW_SHOW : SW_HIDE
                );
            }
        }

        refresh();
    }

    // UPDATE STUDENTS TABLE

    void refreshStudents(
        const vector<Request>& waiting
    ) {

        ListView_DeleteAllItems(studentTable);

        for (const auto& student :
             store.getStudents()) {

            wstring lockerNumbers;
            wstring status;

            bool reserved = false;
            bool occupied = false;
            bool isWaiting = false;

            for (const auto& locker :
                 store.getLockers()) {

                if (locker.status != "Available" &&
                    locker.request.studentId ==
                    student.id) {

                    if (!lockerNumbers.empty())
                        lockerNumbers += L", ";

                    lockerNumbers +=
                        to_wstring(locker.id);

                    if (locker.status == "Reserved")
                        reserved = true;

                    if (locker.status == "Occupied")
                        occupied = true;
                }
            }

            for (const auto& request : waiting) {

                if (request.studentId == student.id) {

                    isWaiting = true;
                    break;
                }
            }

            auto addStatus = [&](const wstring& name) {

                if (!status.empty())
                    status += L" / ";

                status += name;
            };

            if (reserved)
                addStatus(L"Reserved");

            if (occupied)
                addStatus(L"Occupied");

            if (isWaiting)
                addStatus(L"Waiting");

            if (status.empty())
                status = L"Registered";

            if (lockerNumbers.empty())
                lockerNumbers = L"-";

            tableRow(
                studentTable,
                {
                    wide(student.id),
                    wide(student.name),
                    lockerNumbers,
                    status
                }
            );
        }
    }

    // REFRESH DASHBOARD

    void refresh() {

        int available = 0;
        int reserved = 0;
        int occupied = 0;

        for (const auto& l : store.getLockers()) {

            if (l.status == "Available")
                available++;

            else if (l.status == "Reserved")
                reserved++;

            else
                occupied++;

            InvalidateRect(
                cards[l.id - 1], nullptr, TRUE
            );
        }

        wstring summary =

            L"Available: " + to_wstring(available) +

            L"     Reserved: " + to_wstring(reserved) +

            L"     Occupied: " + to_wstring(occupied);

        SetWindowTextW(
            statistics, summary.c_str()
        );

        const auto waiting = store.getWaiting();

        refreshStudents(waiting);

        ListView_DeleteAllItems(waitingTable);

        for (const auto& r : waiting) {

            tableRow(
                waitingTable,
                {
                    wide(r.studentId),
                    wide(r.item),
                    wide(sizeName(r.size)),

                    r.priority == 1 ? L"Urgent" :
                    r.priority == 2 ? L"High" :
                    L"Normal"
                }
            );
        }

        int sortBy = static_cast<int>(
            SendMessageW(
                sortBox, CB_GETCURSEL, 0, 0
            )
        );

        if (sortBy < 0)
            sortBy = 0;

        ListView_DeleteAllItems(historyTable);

        for (const auto& e :
             store.getHistory(sortBy)) {

            tableRow(
                historyTable,
                {
                    date(e.time),
                    wide(e.studentId),
                    wide(e.item),

                    e.lockerId ?
                    to_wstring(e.lockerId) : L"-",

                    wide(e.action)
                }
            );
        }
    }

    // GET SELECTED STUDENT

    string selectedStudentId() {

        int row = ListView_GetNextItem(
            studentTable, -1, LVNI_SELECTED
        );

        const auto& students = store.getStudents();

        if (row < 0 ||
            row >= static_cast<int>(students.size())) {

            message(
                L"Please select a student first.",
                MB_ICONWARNING
            );

            return "";
        }

        return students[row].id;
    }

    void useSelectedStudent(int id) {

        string studentId = selectedStudentId();

        if (studentId.empty())
            return;

        wstring selectedId = wide(studentId);

        if (id == BTN_REQUEST_SELECTED) {

            SetWindowTextW(
                reqId, selectedId.c_str()
            );

            showPage(1);
            SetFocus(reqItem);

        } else {

            SetWindowTextW(
                accessId, selectedId.c_str()
            );

            SetWindowTextW(accessPin, L"");

            int lockerId = 0;
            int count = 0;

            for (const auto& locker :
                 store.getLockers()) {

                if (locker.status != "Available" &&
                    locker.request.studentId ==
                    studentId) {

                    lockerId = locker.id;
                    count++;
                }
            }

            if (count == 1) {

                SetWindowTextW(
                    accessLocker,
                    to_wstring(lockerId).c_str()
                );

            } else {

                SetWindowTextW(accessLocker, L"");
            }

            showPage(2);

            SetFocus(
                count == 1 ?
                accessPin : accessLocker
            );
        }
    }

    // DELETE STUDENT

    void deleteSelectedStudent() {

        string studentId = selectedStudentId();

        if (studentId.empty())
            return;

        wstring prompt =
            L"Are you sure you want to delete student " +
            wide(studentId) + L"?";

        int answer = MessageBoxW(
            window,
            prompt.c_str(),
            L"Confirm Student Deletion",
            MB_YESNO |
            MB_ICONQUESTION |
            MB_DEFBUTTON2
        );

        if (answer == IDYES) {

            Result result =
                store.deleteStudent(studentId);

            finish(result);

            if (result.ok) {

                SetWindowTextW(searchId, L"");
                SetWindowTextW(searchResult, L"");
                SetWindowTextW(reqId, L"");
                SetWindowTextW(accessId, L"");
                SetWindowTextW(accessLocker, L"");
                SetWindowTextW(accessPin, L"");
            }
        }
    }

    // RESET PIN

    void resetSelectedPin() {

        string studentId = value(accessId);

        if (studentId.empty()) {

            message(
                L"Please enter or select a student ID.",
                MB_ICONWARNING
            );

            return;
        }

        int lockerId = number(accessLocker);

        wstring prompt =
            L"Student: " + wide(studentId) +
            L"\nLocker: " + to_wstring(lockerId) +
            L"\n\nConfirm that you have verified "
            L"the student's identity."
            L"\n\nThe old PIN will stop working."
            L"\n\nGenerate a new PIN?";

        int answer = MessageBoxW(
            window,
            prompt.c_str(),
            L"Confirm PIN Reset",
            MB_YESNO |
            MB_ICONQUESTION |
            MB_DEFBUTTON2
        );

        if (answer != IDYES)
            return;

        Result result = store.resetPin(
            studentId, lockerId
        );

        wstring extra;

        if (result.ok) {

            for (const auto& l :
                 store.getLockers()) {

                if (l.id == result.lockerId) {

                    extra =
                        L"\n\nLocker: " +
                        to_wstring(l.id) +

                        L"\nNew Access PIN: " +
                        wide(l.pin) +

                        L"\n\nShare this PIN privately "
                        L"with the student.";

                    break;
                }
            }

            SetWindowTextW(accessPin, L"");
        }

        finish(result, extra);
    }

    // DRAW COLOR-CODED LOCKERS

    void drawCard(DRAWITEMSTRUCT* d) {

        int index = d->CtlID - CARD_BASE;

        const auto& l = store.getLockers()[index];

        COLORREF fill, border, foreground;

        if (l.status == "Available") {

            fill = RGB(230, 247, 237);
            border = RGB(128, 199, 161);
            foreground = RGB(22, 97, 59);

        } else if (l.status == "Reserved") {

            fill = RGB(255, 243, 216);
            border = RGB(225, 188, 101);
            foreground = RGB(128, 86, 16);

        } else {

            fill = RGB(252, 232, 229);
            border = RGB(223, 170, 163);
            foreground = RGB(150, 59, 51);
        }

        HDC dc = d->hDC;
        RECT r = d->rcItem;

        FillRect(dc, &r, background);

        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, 1, border);

        HGDIOBJ oldBrush = SelectObject(dc, brush);
        HGDIOBJ oldPen = SelectObject(dc, pen);

        RoundRect(
            dc, r.left, r.top,
            r.right - 1, r.bottom - 1,
            14, 14
        );

        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);

        DeleteObject(brush);
        DeleteObject(pen);

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, foreground);

        HGDIOBJ oldFont = SelectObject(dc, cardFont);

        wstring title =
            L"LOCKER 0" + to_wstring(l.id);

        int middle = (r.top + r.bottom) / 2;

        RECT first = r;
        first.bottom = middle;

        DrawTextW(
            dc, title.c_str(), -1, &first,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE
        );

        SelectObject(dc, font);

        wstring detail =
            wide(sizeName(l.size)) +
            L"  |  " +
            wide(l.status);

        RECT second = r;
        second.top = middle;

        DrawTextW(
            dc, detail.c_str(), -1, &second,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE
        );

        SelectObject(dc, oldFont);
    }

    // SAVE RECORDS AND SHOW RESULT

    void finish(
        const Result& result,
        const wstring& extra = L""
    ) {

        if (!result.ok) {

            message(
                wide(result.message),
                MB_ICONWARNING
            );

            return;
        }

        try {

            store.save(path);

        } catch (const exception& e) {

            refresh();

            message(
                L"Operation completed in memory, "
                L"but saving failed: " +
                wide(e.what()),
                MB_ICONERROR
            );

            return;
        }

        refresh();

        message(
            wide(result.message) + extra
        );
    }

    // STUDENT SEARCH

    void searchRegisteredStudent() {

        const Student* student =
            store.searchStudent(value(searchId));

        wstring result =
            student ?
            wide(student->id + " | " + student->name) :
            L"Student not found";

        SetWindowTextW(
            searchResult, result.c_str()
        );

        ListView_SetItemState(
            studentTable, -1, 0,
            LVIS_SELECTED | LVIS_FOCUSED
        );

        if (!student)
            return;

        const auto& students = store.getStudents();

        for (int i = 0;
             i < static_cast<int>(students.size());
             i++) {

            if (students[i].id == student->id) {

                ListView_SetItemState(
                    studentTable, i,
                    LVIS_SELECTED | LVIS_FOCUSED,
                    LVIS_SELECTED | LVIS_FOCUSED
                );

                ListView_EnsureVisible(
                    studentTable, i, FALSE
                );

                SetFocus(studentTable);

                break;
            }
        }
    }

    // VIEW ASSIGNED LOCKERS AND PIN

    void viewAssignments() {

        string studentId = value(accessId);

        if (studentId.empty()) {

            message(
                L"Enter or select a student ID first.",
                MB_ICONWARNING
            );

            return;
        }

        wstring info;

        for (const auto& l : store.getLockers()) {

            if (l.status != "Available" &&
                l.request.studentId == studentId) {

                info +=

                    L"Student ID: " + wide(studentId) +

                    L"\nLocker: " + to_wstring(l.id) +

                    L"\nItem: " + wide(l.request.item) +

                    L"\nStatus: " + wide(l.status) +

                    L"\nAccess PIN: " + wide(l.pin) +

                    L"\nDue: " + date(l.dueAt) +

                    L"\n\n";
            }
        }

        if (info.empty())
            info = L"No assigned locker yet.";

        MessageBoxW(
            window,
            info.c_str(),
            L"Assigned Lockers and PIN",
            MB_OK | MB_ICONINFORMATION
        );
    }

    // BUTTON COMMANDS

    void handleCommand(int id, int notification) {

        try {

            switch (id) {

                case NAV_REGISTER:
                    showPage(0);
                    break;

                case NAV_REQUEST:
                    showPage(1);
                    break;

                case NAV_ACCESS:
                    showPage(2);
                    break;

                case NAV_REPORTS:
                    showPage(3);
                    break;

                case BTN_REQUEST_SELECTED:
                case BTN_ACCESS_SELECTED:

                    useSelectedStudent(id);
                    break;

                case BTN_DELETE_STUDENT:

                    deleteSelectedStudent();
                    break;

                case BTN_RESET_PIN:

                    resetSelectedPin();
                    break;

                case BTN_REGISTER: {

                    Result result =
                        store.registerStudent(
                            value(regId),
                            value(regName)
                        );

                    finish(result);

                    if (result.ok) {

                        SetWindowTextW(regId, L"");
                        SetWindowTextW(regName, L"");

                        SetFocus(regId);
                    }

                    break;
                }

                case BTN_REQUEST: {

                    int size = static_cast<int>(
                        SendMessageW(
                            reqSize, CB_GETCURSEL, 0, 0
                        )
                    ) + 1;

                    int priority = static_cast<int>(
                        SendMessageW(
                            reqPriority,
                            CB_GETCURSEL, 0, 0
                        )
                    ) + 1;

                    Result result =
                        store.requestLocker(
                            value(reqId),
                            value(reqItem),
                            size,
                            priority,
                            number(reqHours)
                        );

                    wstring extra;

                    if (result.ok && result.lockerId) {

                        const auto& l =
                            store.getLockers()[
                                result.lockerId - 1
                            ];

                        extra =

                            L"\nLocker: " +
                            to_wstring(l.id) +

                            L"\nAccess PIN: " +
                            wide(l.pin) +

                            L"\nExpected Retrieval: " +
                            date(l.dueAt);
                    }

                    finish(result, extra);

                    if (result.ok)
                        SetWindowTextW(reqItem, L"");

                    break;
                }

                case BTN_STORE:
                case BTN_RETRIEVE:
                case BTN_CANCEL: {

                    string action =

                        id == BTN_STORE ? "store" :

                        id == BTN_RETRIEVE ?
                        "retrieve" : "cancel";

                    finish(
                        store.access(
                            value(accessId),
                            number(accessLocker),
                            value(accessPin),
                            action
                        )
                    );

                    SetWindowTextW(accessPin, L"");

                    break;
                }

                case BTN_ASSIGNMENTS:

                    viewAssignments();
                    break;

                case BTN_SEARCH:

                    searchRegisteredStudent();
                    break;

                case SORT_HISTORY:

                    if (notification == CBN_SELCHANGE)
                        refresh();

                    break;
            }

        } catch (const exception& e) {

            message(
                wide(e.what()),
                MB_ICONERROR
            );
        }
    }

    // MAIN WINDOW DESIGN

    void initialize() {

        HWND title = control(
            L"STATIC", L"SmartStore",
            SS_LEFT, 24, 18, 400, 43
        );

        SendMessageW(
            title, WM_SETFONT,
            reinterpret_cast<WPARAM>(titleFont),
            TRUE
        );

        statistics = control(
            L"STATIC", L"", SS_RIGHT,
            440, 33, 528, 28
        );

        for (int i = 0; i < 6; i++) {

            cards[i] = control(
                L"STATIC", L"", SS_OWNERDRAW,
                24 + (i % 3) * 320,
                76 + (i / 3) * 70,
                304, 64,
                CARD_BASE + i
            );
        }

        button(
            L"Students", NAV_REGISTER,
            24, 224, 220
        );

        button(
            L"Request Storage", NAV_REQUEST,
            264, 224, 220
        );

        button(
            L"Locker Access", NAV_ACCESS,
            504, 224, 220
        );

        button(
            L"Waiting and History", NAV_REPORTS,
            744, 224, 224
        );

        createRegisterPage();
        createRequestPage();
        createAccessPage();
        createReportsPage();

        layoutReady = true;

        resizeControls();
        showPage(0);
    }

    // WINDOWS MESSAGE HANDLER

    static LRESULT CALLBACK windowProc(
        HWND hwnd,
        UINT msg,
        WPARAM wParam,
        LPARAM lParam
    ) {

        if (msg == WM_NCCREATE) {

            auto* cs =
                reinterpret_cast<CREATESTRUCTW*>(
                    lParam
                );

            auto* self =
                static_cast<MainWindow*>(
                    cs->lpCreateParams
                );

            self->window = hwnd;

            SetWindowLongPtrW(
                hwnd, GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(self)
            );
        }

        auto* self =
            reinterpret_cast<MainWindow*>(
                GetWindowLongPtrW(
                    hwnd, GWLP_USERDATA
                )
            );

        if (!self)
            return DefWindowProcW(
                hwnd, msg, wParam, lParam
            );

        switch (msg) {

            case WM_CREATE:

                try {

                    self->initialize();

                } catch (const exception& e) {

                    MessageBoxA(
                        hwnd, e.what(),
                        "Startup Error",
                        MB_OK | MB_ICONERROR
                    );

                    return -1;
                }

                return 0;

            case WM_SIZE:

                if (wParam != SIZE_MINIMIZED)
                    self->resizeControls();

                return 0;

            case WM_GETMINMAXINFO: {

                auto* info =
                    reinterpret_cast<MINMAXINFO*>(
                        lParam
                    );

                RECT minimum = {
                    0, 0, BASE_WIDTH, BASE_HEIGHT
                };

                AdjustWindowRect(
                    &minimum,
                    WS_OVERLAPPEDWINDOW,
                    FALSE
                );

                int minWidth =
                    minimum.right - minimum.left;

                int minHeight =
                    minimum.bottom - minimum.top;

                MONITORINFO monitorInfo{};
                monitorInfo.cbSize =
                    sizeof(monitorInfo);

                HMONITOR monitor =
                    MonitorFromWindow(
                        hwnd,
                        MONITOR_DEFAULTTONEAREST
                    );

                if (GetMonitorInfoW(
                    monitor, &monitorInfo
                )) {

                    int workWidth =
                        monitorInfo.rcWork.right -
                        monitorInfo.rcWork.left;

                    int workHeight =
                        monitorInfo.rcWork.bottom -
                        monitorInfo.rcWork.top;

                    minWidth =
                        std::min(minWidth, workWidth);

                    minHeight =
                        std::min(minHeight, workHeight);
                }

                info->ptMinTrackSize.x = minWidth;
                info->ptMinTrackSize.y = minHeight;

                return 0;
            }

            case WM_COMMAND:

                self->handleCommand(
                    LOWORD(wParam),
                    HIWORD(wParam)
                );

                return 0;

            case WM_DRAWITEM: {

                auto* d =
                    reinterpret_cast<DRAWITEMSTRUCT*>(
                        lParam
                    );

                if (d->CtlID >= CARD_BASE &&
                    d->CtlID < CARD_BASE + 6) {

                    self->drawCard(d);
                    return TRUE;
                }

                break;
            }

            case WM_CTLCOLORSTATIC: {

                HDC dc =
                    reinterpret_cast<HDC>(wParam);

                SetTextColor(
                    dc, RGB(32, 55, 46)
                );

                SetBkMode(dc, TRANSPARENT);

                return reinterpret_cast<LRESULT>(
                    self->background
                );
            }

            case WM_DESTROY:

                PostQuitMessage(0);
                return 0;
        }

        return DefWindowProcW(
            hwnd, msg, wParam, lParam
        );
    }

    HFONT makeFont(int size, int weight) {

        return CreateFontW(
            -size, 0, 0, 0, weight,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH,
            L"Segoe UI"
        );
    }

public:

    MainWindow(HINSTANCE hInstance)
        : instance(hInstance) {

        font = makeFont(17, FW_NORMAL);
        titleFont = makeFont(30, FW_BOLD);
        cardFont = makeFont(19, FW_SEMIBOLD);

        background = CreateSolidBrush(
            RGB(243, 247, 245)
        );
    }

    int run(int show) {

        (void)show;

        store.load(path);

        INITCOMMONCONTROLSEX controls{};

        controls.dwSize = sizeof(controls);
        controls.dwICC = ICC_LISTVIEW_CLASSES;

        InitCommonControlsEx(&controls);

        WNDCLASSW wc{};

        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = windowProc;
        wc.hInstance = instance;

        wc.lpszClassName = L"SmartStoreWindow";

        wc.hCursor = LoadCursorW(
            nullptr, IDC_ARROW
        );

        wc.hbrBackground = background;

        if (!RegisterClassW(&wc))
            throw runtime_error(
                "Could not register window."
            );

        DWORD style =
            WS_OVERLAPPEDWINDOW |
            WS_CLIPCHILDREN;

        RECT r = {
            0, 0, BASE_WIDTH, BASE_HEIGHT
        };

        AdjustWindowRect(
            &r, style, FALSE
        );

        HWND hwnd = CreateWindowExW(
            0,
            wc.lpszClassName,
            L"SmartStore - Campus Storage Management",
            style,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            r.right - r.left,
            r.bottom - r.top,
            nullptr,
            nullptr,
            instance,
            this
        );

        if (!hwnd)
            throw runtime_error(
                "Could not create window."
            );

        ShowWindow(hwnd, SW_MAXIMIZE);
        UpdateWindow(hwnd);

        MSG msg{};
        int status;

        while (
            (status = GetMessageW(
                &msg, nullptr, 0, 0
            )) > 0
        ) {

            if (!IsDialogMessageW(hwnd, &msg)) {

                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }

        UnregisterClassW(
            wc.lpszClassName, instance
        );

        return status == -1
            ? 1
            : static_cast<int>(msg.wParam);
    }

    ~MainWindow() {

        DeleteObject(font);
        DeleteObject(titleFont);
        DeleteObject(cardFont);
        DeleteObject(background);
    }
};

// MAIN FUNCTION

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    LPSTR,
    int show
) {

    try {

        MainWindow app(hInstance);

        return app.run(show);

    } catch (const exception& e) {

        MessageBoxA(
            nullptr, e.what(),
            "SmartStore Error",
            MB_OK | MB_ICONERROR
        );

        return 1;
    }
}