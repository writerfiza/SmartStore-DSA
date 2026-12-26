#include "SmartStore.hpp"
#include <QtWidgets>
#include <QDateTime>
#include <exception>

class MainWindow : public QMainWindow {

private:
    SmartStore store;

    const std::string path = "smartstore_data.txt";

    QLabel* cards[6];
    QLabel* statistics;

    QTableWidget* waitingTable;
    QTableWidget* historyTable;

    QComboBox* sortBox;

    // Convert C++ string into Qt string
    static QString q(const std::string& s) {
        return QString::fromStdString(s);
    }

    static std::string value(QLineEdit* field) {
        return field->text().trimmed().toStdString();
    }

    static QString date(long long t) {
        return QDateTime::fromSecsSinceEpoch(t)
            .toString("dd MMM yyyy, hh:mm");
    }

    // Create tables
    QTableWidget* makeTable(const QStringList& columns) {

        auto* table = new QTableWidget(0, columns.size());

        table->setHorizontalHeaderLabels(columns);

        table->horizontalHeader()
            ->setSectionResizeMode(QHeaderView::Stretch);

        table->verticalHeader()->hide();

        table->setEditTriggers(
            QAbstractItemView::NoEditTriggers
        );

        table->setAlternatingRowColors(true);

        // Sorting is performed by our custom merge sort.
        table->setSortingEnabled(false);

        return table;
    }

    void fillRow(
        QTableWidget* table,
        const QStringList& values
    ) {
        int row = table->rowCount();

        table->insertRow(row);

        for (int c = 0; c < values.size(); c++) {
            table->setItem(
                row, c,
                new QTableWidgetItem(values[c])
            );
        }
    }

    // Update locker dashboard
    void refresh() {

        int available = 0;
        int reserved = 0;
        int occupied = 0;

        for (const auto& l : store.getLockers()) {

            QString background, border, color;

            if (l.status == "Available") {

                available++;

                background = "#e6f7ed";
                border = "#80c7a1";
                color = "#16613b";

            } else if (l.status == "Reserved") {

                reserved++;

                background = "#fff3d8";
                border = "#e1bc65";
                color = "#805610";

            } else {

                occupied++;

                background = "#fce8e5";
                border = "#dfaaa3";
                color = "#963b33";
            }

            cards[l.id - 1]->setText(
                QString("LOCKER %1\n%2\n%3")
                    .arg(l.id, 2, 10, QChar('0'))
                    .arg(q(sizeName(l.size)))
                    .arg(q(l.status))
            );

            cards[l.id - 1]->setStyleSheet(
                QString(
                    "QLabel {"
                    "background: %1;"
                    "border: 1px solid %2;"
                    "color: %3;"
                    "border-radius: 12px;"
                    "font-weight: 600;"
                    "padding: 12px;"
                    "}"
                ).arg(background, border, color)
            );
        }

        statistics->setText(
            QString(
                "Available: %1     Reserved: %2     Occupied: %3"
            ).arg(available)
             .arg(reserved)
             .arg(occupied)
        );

        // Update waiting list
        waitingTable->setRowCount(0);

        for (const auto& r : store.getWaiting()) {

            fillRow(waitingTable, {
                q(r.studentId),
                q(r.item),
                q(sizeName(r.size)),

                r.priority == 1 ? "Urgent" :
                r.priority == 2 ? "High" :
                "Normal"
            });
        }

        // Update history
        historyTable->setRowCount(0);

        for (const auto& e :
             store.getHistory(sortBox->currentIndex())) {

            fillRow(historyTable, {
                date(e.time),
                q(e.studentId),
                q(e.item),

                e.lockerId
                    ? QString::number(e.lockerId)
                    : "-",

                q(e.action)
            });
        }
    }

    // Display operation result and save data
    void finish(const Result& result,
                QString extra = "") {

        if (!result.ok) {

            QMessageBox::warning(
                this,
                "SmartStore",
                q(result.message)
            );

            return;
        }

        try {
            store.save(path);

        } catch (const std::exception& e) {

            refresh();

            QMessageBox::warning(
                this,
                "Save Failed",
                QString(
                    "Operation completed in memory, "
                    "but saving failed: %1"
                ).arg(q(e.what()))
            );

            return;
        }

        refresh();

        QMessageBox::information(
            this,
            "SmartStore",
            q(result.message) + extra
        );
    }

    // ================= REGISTRATION PAGE =================

    QWidget* registrationPage() {

        auto* page = new QWidget;

        auto* form = new QFormLayout(page);

        auto* studentId = new QLineEdit;
        auto* name = new QLineEdit;

        auto* button =
            new QPushButton("Register Student");

        studentId->setPlaceholderText("Enter registration ID");
        name->setPlaceholderText("Enter full name");

        form->addRow("Registration ID", studentId);
        form->addRow("Full Name", name);
        form->addRow(button);

        connect(
            button,
            &QPushButton::clicked,
            this,
            [=] {

                auto result = store.registerStudent(
                    value(studentId),
                    value(name)
                );

                finish(result);

                if (result.ok) {
                    studentId->clear();
                    name->clear();
                }
            }
        );

        return page;
    }

    // ================= REQUEST STORAGE PAGE =================

    QWidget* requestPage() {

        auto* page = new QWidget;

        auto* form = new QFormLayout(page);

        auto* studentId = new QLineEdit;
        auto* item = new QLineEdit;

        auto* size = new QComboBox;
        auto* priority = new QComboBox;

        auto* hours = new QSpinBox;

        auto* button =
            new QPushButton("Request Locker");

        size->addItems({
            "Small", "Medium", "Large"
        });

        priority->addItems({
            "Urgent", "High", "Normal"
        });

        priority->setCurrentIndex(2);

        hours->setRange(1, 168);
        hours->setValue(2);
        hours->setSuffix(" hours");

        form->addRow("Registration ID", studentId);
        form->addRow("Item Description", item);
        form->addRow("Locker Size", size);
        form->addRow("Priority", priority);
        form->addRow("Expected Duration", hours);
        form->addRow(button);

        connect(
            button,
            &QPushButton::clicked,
            this,
            [=] {

                auto result = store.requestLocker(
                    value(studentId),
                    value(item),
                    size->currentIndex() + 1,
                    priority->currentIndex() + 1,
                    hours->value()
                );

                QString extra;

                if (result.ok && result.lockerId) {

                    const auto& l =
                        store.getLockers()[result.lockerId - 1];

                    extra = QString(
                        "\nLocker: %1"
                        "\nAccess PIN: %2"
                        "\nExpected Retrieval: %3"
                    ).arg(l.id)
                     .arg(q(l.pin))
                     .arg(date(l.dueAt));
                }

                finish(result, extra);

                if (result.ok)
                    item->clear();
            }
        );

        return page;
    }

    // ================= LOCKER ACCESS PAGE =================

    QWidget* accessPage() {

        auto* page = new QWidget;

        auto* form = new QFormLayout(page);

        auto* studentId = new QLineEdit;
        auto* lockerId = new QSpinBox;
        auto* pin = new QLineEdit;

        lockerId->setRange(1, 6);

        pin->setEchoMode(QLineEdit::Password);
        pin->setMaxLength(6);

        form->addRow("Registration ID", studentId);
        form->addRow("Locker Number", lockerId);
        form->addRow("Access PIN", pin);

        auto* buttons = new QHBoxLayout;

        auto* stored = new QPushButton("Store Item");

        auto* retrieved =
            new QPushButton("Retrieve Item");

        auto* cancelled =
            new QPushButton("Cancel Reservation");

        buttons->addWidget(stored);
        buttons->addWidget(retrieved);
        buttons->addWidget(cancelled);

        form->addRow(buttons);

        auto* assignments =
            new QPushButton("View Assigned Lockers and PIN");

        form->addRow(assignments);

        auto action = [=](const std::string& command) {

            finish(
                store.access(
                    value(studentId),
                    lockerId->value(),
                    value(pin),
                    command
                )
            );

            pin->clear();
        };

        connect(
            stored,
            &QPushButton::clicked,
            this,
            [=] { action("store"); }
        );

        connect(
            retrieved,
            &QPushButton::clicked,
            this,
            [=] { action("retrieve"); }
        );

        connect(
            cancelled,
            &QPushButton::clicked,
            this,
            [=] { action("cancel"); }
        );

        connect(
            assignments,
            &QPushButton::clicked,
            this,
            [=] {

                QString info;

                for (const auto& l :
                     store.getLockers()) {

                    if (l.status != "Available" &&

                        l.request.studentId ==
                        value(studentId)) {

                        info += QString(
                            "Locker: %1"
                            "\nItem: %2"
                            "\nStatus: %3"
                            "\nPIN: %4"
                            "\nDue: %5\n\n"
                        ).arg(l.id)
                         .arg(q(l.request.item))
                         .arg(q(l.status))
                         .arg(q(l.pin))
                         .arg(date(l.dueAt));
                    }
                }

                QMessageBox box(this);

                box.setWindowTitle("Assigned Lockers");

                box.setTextFormat(Qt::PlainText);

                box.setText(
                    info.isEmpty()
                    ? "No assigned locker."
                    : info
                );

                box.exec();
            }
        );

        return page;
    }

    // ================= REPORTS PAGE =================

    QWidget* reportsPage() {

        auto* page = new QWidget;

        auto* layout = new QVBoxLayout(page);

        auto* searchRow = new QHBoxLayout;

        auto* studentId = new QLineEdit;

        studentId->setPlaceholderText(
            "Enter registration ID"
        );

        auto* search =
            new QPushButton("Search Student");

        auto* found = new QLabel;

        found->setTextFormat(Qt::PlainText);

        searchRow->addWidget(studentId, 1);
        searchRow->addWidget(search);
        searchRow->addWidget(found, 2);

        layout->addLayout(searchRow);

        // Binary search
        connect(
            search,
            &QPushButton::clicked,
            this,
            [=] {

                const Student* s =
                    store.searchStudent(value(studentId));

                found->setText(
                    s ? q(s->id + " | " + s->name)
                      : "Student not found"
                );
            }
        );

        layout->addWidget(
            new QLabel("Waiting List - Order by Locker Size")
        );

        waitingTable = makeTable({
            "Student",
            "Item",
            "Size",
            "Priority"
        });

        layout->addWidget(waitingTable, 1);

        auto* sortRow = new QHBoxLayout;

        sortRow->addWidget(
            new QLabel("Access History")
        );

        sortBox = new QComboBox;

        sortBox->addItems({
            "Sort by Time",
            "Sort by Student ID",
            "Sort by Locker"
        });

        sortRow->addStretch();
        sortRow->addWidget(sortBox);

        layout->addLayout(sortRow);

        historyTable = makeTable({
            "Time",
            "Student",
            "Item",
            "Locker",
            "Action"
        });

        layout->addWidget(historyTable, 2);

        connect(
            sortBox,
            &QComboBox::currentIndexChanged,
            this,
            [this](int) {
                refresh();
            }
        );

        return page;
    }

public:

    MainWindow() {

        store.load(path);

        setWindowTitle("SmartStore - Campus Storage");

        resize(1100, 780);

        setMinimumSize(760, 600);

        auto* central = new QWidget;

        auto* layout = new QVBoxLayout(central);

        layout->setContentsMargins(24, 20, 24, 20);

        layout->setSpacing(16);

        setCentralWidget(central);

        // Main title
        auto* title = new QLabel("SmartStore");

        title->setObjectName("title");

        layout->addWidget(title);

        statistics = new QLabel;

        statistics->setObjectName("statistics");

        layout->addWidget(statistics);

        // Locker dashboard
        auto* grid = new QGridLayout;

        for (int i = 0; i < 6; i++) {

            cards[i] = new QLabel;

            cards[i]->setAlignment(Qt::AlignCenter);

            cards[i]->setMinimumHeight(96);

            grid->addWidget(
                cards[i],
                i / 3,
                i % 3
            );
        }

        layout->addLayout(grid);

        // Application tabs
        auto* tabs = new QTabWidget;

        tabs->addTab(
            registrationPage(),
            "Register"
        );

        tabs->addTab(
            requestPage(),
            "Request Storage"
        );

        tabs->addTab(
            accessPage(),
            "Locker Access"
        );

        tabs->addTab(
            reportsPage(),
            "Waiting & History"
        );

        layout->addWidget(tabs, 1);

        // GUI styling
        setStyleSheet(R"(

            QMainWindow {
                background: #f3f7f5;
            }

            QLabel {
                color: #20372e;
                font-size: 14px;
            }

            QLabel#title {
                font-size: 32px;
                font-weight: 700;
                color: #17664f;
            }

            QLabel#statistics {
                font-size: 16px;
                font-weight: 600;
                padding: 10px;
                background: white;
                border-radius: 8px;
            }

            QTabWidget::pane {
                background: white;
                border: 1px solid #d7e4dc;
                border-radius: 8px;
            }

            QTabBar::tab {
                padding: 12px 20px;
                background: #e2ebe6;
                color: #314b3c;
            }

            QTabBar::tab:selected {
                background: #17664f;
                color: white;
            }

            QLineEdit, QComboBox, QSpinBox {
                padding: 8px;
                border: 1px solid #bfd0c6;
                border-radius: 6px;
                background: white;
            }

            QPushButton {
                background: #17664f;
                color: white;
                padding: 10px 14px;
                border: 0;
                border-radius: 6px;
                font-weight: 600;
            }

            QPushButton:hover {
                background: #104d3b;
            }

            QTableWidget {
                background: white;
                alternate-background-color: #f3f7f5;
                gridline-color: #e2ebe6;
            }

            QHeaderView::section {
                background: #e2ebe6;
                padding: 7px;
                border: 0;
            }

        )");

        refresh();
    }
};

// ================= MAIN FUNCTION =================

int main(int argc, char* argv[]) {

    QApplication app(argc, argv);

    app.setStyle("Fusion");

    try {

        MainWindow window;

        window.show();

        return app.exec();

    } catch (const std::exception& e) {

        QMessageBox::critical(
            nullptr,
            "SmartStore",
            QString::fromUtf8(e.what())
        );

        return 1;
    }
}