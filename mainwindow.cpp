#include "mainwindow.h"
#include "moderninterface.h"
#include "ganttwidget.h"
#include "Process.h"
#include "Scheduler.h"
#include "Results.h"

#include <QTableWidget>
#include <QHeaderView>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPropertyAnimation>
#include <vector>

// Text of a "stat card": small caption on top, big number below
static QString statText(const QString &title, const QString &value)
{
    return "<span style='color:#8b8ba7; font-size:12px;'>" + title + "</span><br>"
                                                                     "<span style='font-size:26px; font-weight:bold;'>" + value + "</span>";
}

// Makes a table exactly tall enough to show all of its rows (no inner scrolling)
static void fitTableHeight(QTableWidget *table)
{
    int h = table->horizontalHeader()->sizeHint().height() + 2 * table->frameWidth();
    for (int i = 0; i < table->rowCount(); i++)
        h += table->rowHeight(i);
    table->setFixedHeight(h);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("CPU Scheduling Simulator");
    resize(1000, 900);
    applyStyle();

    // ---- Header ----
    QLabel *title = new QLabel("CPU Scheduling Simulator");
    title->setObjectName("titleLabel");
    QLabel *subtitle = new QLabel("FCFS  ·  SJF  ·  SRTF  ·  Priority  ·  Round Robin");
    subtitle->setObjectName("subtitleLabel");

    // ---- Control bar: algorithm choice, quantum, run button ----
    algoBox = new QComboBox;
    algoBox->addItems({"FCFS", "SJF", "SRTF", "Priority", "Round Robin"});

    quantumLabel = new QLabel("Quantum:");
    quantumBox = new QSpinBox;
    quantumBox->setRange(1, 100);
    quantumBox->setValue(2);

    QPushButton *runButton = new QPushButton("Run Simulation");
    runButton->setObjectName("runButton");
    runButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout *topRow = new QHBoxLayout;
    topRow->setContentsMargins(16, 12, 16, 12);
    topRow->setSpacing(10);
    topRow->addWidget(new QLabel("Algorithm:"));
    topRow->addWidget(algoBox);
    topRow->addWidget(quantumLabel);
    topRow->addWidget(quantumBox);
    topRow->addStretch();
    topRow->addWidget(runButton);

    QFrame *controlCard = new QFrame;
    controlCard->setObjectName("card");
    controlCard->setLayout(topRow);

    // ---- Input table ----
    inputTable = new QTableWidget(0, 4);
    inputTable->setHorizontalHeaderLabels({"Process", "Arrival", "Burst", "Priority"});
    inputTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    inputTable->verticalHeader()->setVisible(false);
    inputTable->verticalHeader()->setDefaultSectionSize(36);
    inputTable->setAlternatingRowColors(true);
    inputTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QPushButton *addButton = new QPushButton("Add Process");
    QPushButton *removeButton = new QPushButton("Remove Selected");
    addButton->setCursor(Qt::PointingHandCursor);
    removeButton->setCursor(Qt::PointingHandCursor);

    QHBoxLayout *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(addButton);
    buttonRow->addWidget(removeButton);
    buttonRow->addStretch();

    // ---- Gantt chart ----
    gantt = new GanttWidget;

    // ---- Results table ----
    resultTable = new QTableWidget(0, 6);
    resultTable->setHorizontalHeaderLabels(
        {"Process", "Arrival", "Burst", "Completion", "Waiting", "Turnaround"});
    resultTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    resultTable->verticalHeader()->setVisible(false);
    resultTable->verticalHeader()->setDefaultSectionSize(36);
    resultTable->setAlternatingRowColors(true);
    resultTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    resultTable->setEditTriggers(QAbstractItemView::NoEditTriggers); // read-only

    // ---- Average cards ----
    avgWaitingLabel = new QLabel(statText("AVERAGE WAITING TIME", "-"));
    avgTurnaroundLabel = new QLabel(statText("AVERAGE TURNAROUND TIME", "-"));
    avgWaitingLabel->setObjectName("statLabel");
    avgTurnaroundLabel->setObjectName("statLabel");
    avgWaitingLabel->setAlignment(Qt::AlignCenter);
    avgTurnaroundLabel->setAlignment(Qt::AlignCenter);

    QHBoxLayout *averagesRow = new QHBoxLayout;
    averagesRow->setSpacing(14);
    averagesRow->addWidget(avgWaitingLabel, 1);
    averagesRow->addWidget(avgTurnaroundLabel, 1);

    // ---- Put everything in one vertical layout ----
    auto makeSection = [](const QString &text) {
        QLabel *label = new QLabel(text);
        label->setObjectName("sectionLabel");
        return label;
    };

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(28, 22, 28, 22);
    mainLayout->setSpacing(10);
    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);
    mainLayout->addWidget(controlCard);
    mainLayout->addWidget(makeSection("Processes"));
    mainLayout->addWidget(inputTable);
    mainLayout->addLayout(buttonRow);
    mainLayout->addWidget(makeSection("Gantt Chart"));
    mainLayout->addWidget(gantt);
    mainLayout->addWidget(makeSection("Results"));
    mainLayout->addWidget(resultTable);
    mainLayout->addLayout(averagesRow);

    QWidget *central = new QWidget;
    central->setLayout(mainLayout);

    // The page scrolls if it is taller than the window
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(central);
    setCentralWidget(scroll);

    // ---- Connect buttons to functions ----
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addRow);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::removeRow);
    connect(runButton, &QPushButton::clicked, this, &MainWindow::runSimulation);
    connect(algoBox, &QComboBox::currentIndexChanged, this, &MainWindow::onAlgorithmChanged);

    // ---- Start with the same example data as the console version: arrival, burst, priority ----
    int sample[4][3] = { {0, 5, 2}, {1, 3, 1}, {2, 8, 4}, {3, 6, 3} };
    for (auto &s : sample) {
        addRow();
        int row = inputTable->rowCount() - 1;
        for (int c = 0; c < 3; c++)
            inputTable->item(row, c + 1)->setText(QString::number(s[c]));
    }

    onAlgorithmChanged();

    // Fade the window in when the program starts
    setWindowOpacity(0.0);
    QPropertyAnimation *fade = new QPropertyAnimation(this, "windowOpacity", this);
    fade->setDuration(600);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->start(QAbstractAnimation::DeleteWhenStopped);

    // Run once at startup so the chart is already there
    runSimulation();

    // Keep the original interface intact and place the second GUI beside it.
    // Both pages call the scheduler implementation from this project.
    QWidget *classicInterface = takeCentralWidget();
    auto *modernInterface = new ModernInterface;
    auto *interfaceStack = new QStackedWidget;
    interfaceStack->addWidget(classicInterface);
    interfaceStack->addWidget(modernInterface);

    auto *interfaceSelector = new QComboBox;
    interfaceSelector->setObjectName("interfaceSelector");
    interfaceSelector->addItems({"Style 1", "Style 2"});
    auto *selectorLabel = new QLabel("Choose interface:");
    selectorLabel->setObjectName("interfaceSelectorLabel");
    auto *selectorRow = new QHBoxLayout;
    selectorRow->setContentsMargins(8, 6, 8, 2);
    selectorRow->addWidget(selectorLabel);
    selectorRow->addWidget(interfaceSelector);
    selectorRow->addStretch();

    auto *appPage = new QWidget;
    appPage->setObjectName("appPage");
    appPage->setAttribute(Qt::WA_StyledBackground, true);
    auto *appLayout = new QVBoxLayout(appPage);
    appLayout->setContentsMargins(8, 6, 8, 8);
    appLayout->setSpacing(4);
    appLayout->addLayout(selectorRow);
    appLayout->addWidget(interfaceStack);
    setCentralWidget(appPage);

    // Keep the area outside Style 2's cards on the same canvas color as that
    // interface. Style 1 retains the original dark/purple application frame.
    auto applyOuterStyle = [appPage, selectorLabel, interfaceSelector]
                           (int styleIndex, bool darkMode) {
        if (styleIndex == 0) {
            appPage->setStyleSheet(
                "QWidget#appPage { background-color: #1e1e2e; }");
            selectorLabel->setStyleSheet(QString());
            interfaceSelector->setStyleSheet(QString());
            return;
        }

        const QString canvas = darkMode ? "#101a19" : "#f2f5ef";
        const QString surface = darkMode ? "#182625" : "#ffffff";
        const QString ink = darkMode ? "#edf6ee" : "#182e28";
        const QString muted = darkMode ? "#a9bdb5" : "#546962";
        const QString line = darkMode ? "#314541" : "#dce6df";
        const QString hover = darkMode ? "#2a4a40" : "#dbeee0";

        appPage->setStyleSheet(
            QString("QWidget#appPage { background-color: %1; }").arg(canvas));
        selectorLabel->setStyleSheet(
            QString("QLabel { color: %1; background: transparent; }").arg(ink));
        QString selectorStyle = QStringLiteral(R"QSS(
            QComboBox {
                color: %1; background-color: %2;
                border: 1px solid %3; border-radius: 8px;
                padding: 6px 10px; min-height: 22px;
            }
            QComboBox:hover { border-color: %4; }
            QComboBox QAbstractItemView {
                color: %1; background-color: %2;
                border: 1px solid %3; selection-background-color: %5;
            }
        )QSS");
        interfaceSelector->setStyleSheet(
            selectorStyle.arg(ink).arg(surface).arg(line).arg(muted).arg(hover));
    };

    applyOuterStyle(0, false);

    connect(modernInterface, &ModernInterface::themeChanged, this,
            [interfaceSelector, applyOuterStyle](bool darkMode) {
        if (interfaceSelector->currentIndex() == 1)
            applyOuterStyle(1, darkMode);
    });

    connect(interfaceSelector, &QComboBox::currentIndexChanged, this,
            [this, interfaceStack, modernInterface, applyOuterStyle](int nextIndex) {
        interfaceStack->setCurrentIndex(nextIndex);
        applyOuterStyle(nextIndex, modernInterface->isDarkMode());

        if (nextIndex == 1) {
            std::vector<ModernInterface::ProcessInput> sharedInputs;
            sharedInputs.reserve(inputTable->rowCount());
            for (int row = 0; row < inputTable->rowCount(); ++row) {
                sharedInputs.push_back({
                    inputTable->item(row, 1)->text().toInt(),
                    inputTable->item(row, 2)->text().toInt(),
                    inputTable->item(row, 3)->text().toInt()
                });
            }
            modernInterface->setProcessInputs(sharedInputs);
            modernInterface->setSchedulingOptions(algoBox->currentIndex(),
                                                   quantumBox->value());
            if (!sharedInputs.empty())
                modernInterface->runCurrentSchedule();
        } else {
            const auto sharedInputs = modernInterface->processInputs();
            inputTable->setRowCount(0);
            for (const auto &process : sharedInputs) {
                addRow();
                const int row = inputTable->rowCount() - 1;
                inputTable->item(row, 1)->setText(QString::number(process.arrival));
                inputTable->item(row, 2)->setText(QString::number(process.burst));
                inputTable->item(row, 3)->setText(QString::number(process.priority));
            }
            algoBox->setCurrentIndex(modernInterface->selectedAlgorithm());
            quantumBox->setValue(modernInterface->selectedQuantum());
            onAlgorithmChanged();
            if (!sharedInputs.empty()) {
                runSimulation();
            } else {
                resultTable->setRowCount(0);
                avgWaitingLabel->setText(statText("AVERAGE WAITING TIME", "-"));
                avgTurnaroundLabel->setText(statText("AVERAGE TURNAROUND TIME", "-"));
                gantt->setBlocks({});
            }
        }
    });
}

// Adds an empty row (P1, P2, ... numbering is automatic)
void MainWindow::addRow()
{
    int row = inputTable->rowCount();
    inputTable->insertRow(row);

    QTableWidgetItem *idItem = new QTableWidgetItem("P" + QString::number(row + 1));
    idItem->setFlags(idItem->flags() & ~Qt::ItemIsEditable);   // can't edit the name
    idItem->setTextAlignment(Qt::AlignCenter);
    idItem->setForeground(GanttWidget::processColor(row + 1)); // same color as the chart
    inputTable->setItem(row, 0, idItem);

    for (int col = 1; col < 4; col++) {
        QTableWidgetItem *item = new QTableWidgetItem("0");
        item->setTextAlignment(Qt::AlignCenter);
        inputTable->setItem(row, col, item);
    }

    fitTableHeight(inputTable);
}

// Removes the selected row (or the last one) and renumbers the rest
void MainWindow::removeRow()
{
    int row = inputTable->currentRow();
    if (row < 0)
        row = inputTable->rowCount() - 1;
    if (row < 0)
        return;

    inputTable->removeRow(row);
    for (int i = 0; i < inputTable->rowCount(); i++) {
        inputTable->item(i, 0)->setText("P" + QString::number(i + 1));
        inputTable->item(i, 0)->setForeground(GanttWidget::processColor(i + 1));
    }

    fitTableHeight(inputTable);
}

// The quantum box only matters for Round Robin, so hide it otherwise
void MainWindow::onAlgorithmChanged()
{
    bool isRR = (algoBox->currentText() == "Round Robin");
    quantumLabel->setVisible(isRR);
    quantumBox->setVisible(isRR);
}

// Reads the table, runs the chosen algorithm (your simulate()), shows the results
void MainWindow::runSimulation()
{
    int n = inputTable->rowCount();
    if (n == 0) {
        QMessageBox::warning(this, "No processes", "Add at least one process first.");
        return;
    }

    // 1. Read the input table into a list of Process objects (using your makeProcess)
    std::vector<Process> p;
    for (int row = 0; row < n; row++) {
        bool ok1, ok2, ok3;
        int arrival = inputTable->item(row, 1)->text().toInt(&ok1);
        int burst = inputTable->item(row, 2)->text().toInt(&ok2);
        int priority = inputTable->item(row, 3)->text().toInt(&ok3);

        // the simulation moves one time unit at a time, so keep the numbers reasonable
        if (!ok1 || !ok2 || !ok3 || arrival < 0 || burst <= 0 || arrival > 1000 || burst > 1000) {
            QMessageBox::warning(this, "Invalid input",
                                 "Row " + QString::number(row + 1) +
                                     ": use whole numbers, with arrival from 0 to 1000 and burst from 1 to 1000.");
            return;
        }

        p.push_back(makeProcess(row + 1, arrival, burst, priority));
    }

    // 2. Run the chosen algorithm: simulate() returns the timeline,
    //    one process id per time unit (0 = idle)
    const int types[] = { FCFS, SJF, SRTF, PRIORITY, RR };   // same order as the dropdown
    int type = types[algoBox->currentIndex()];
    std::vector<int> timeline = simulate(p, type, quantumBox->value());

    // 3. Turn the timeline into Gantt blocks and work out waiting/turnaround times
    std::vector<GanttBlock> blocks = makeGantt(timeline);
    double avgWaiting = 0, avgTurnaround = 0;
    calcResults(p, avgWaiting, avgTurnaround);

    // 4. Show the results (the list is still in process-number order)
    resultTable->setRowCount(n);
    fitTableHeight(resultTable);
    for (int i = 0; i < n; i++) {
        const Process &proc = p[i];
        QStringList values = {"P" + QString::number(proc.id),
                              QString::number(proc.arrival),
                              QString::number(proc.burst),
                              QString::number(proc.finish),
                              QString::number(proc.waiting),
                              QString::number(proc.turnaround)};
        for (int c = 0; c < 6; c++) {
            QTableWidgetItem *item = new QTableWidgetItem(values[c]);
            item->setTextAlignment(Qt::AlignCenter);
            if (c == 0)
                item->setForeground(GanttWidget::processColor(proc.id));
            resultTable->setItem(i, c, item);
        }
    }

    avgWaitingLabel->setText(statText("AVERAGE WAITING TIME",
                                      QString::number(avgWaiting, 'f', 2)));
    avgTurnaroundLabel->setText(statText("AVERAGE TURNAROUND TIME",
                                         QString::number(avgTurnaround, 'f', 2)));

    gantt->setBlocks(blocks);
}

// The whole look of the app: colors, fonts, rounded corners (Qt stylesheet, like CSS)
void MainWindow::applyStyle()
{
    setStyleSheet(R"QSS(
        QWidget {
            background-color: #1e1e2e;
            color: #e6e6f0;
            font-family: "Segoe UI";
            font-size: 14px;
        }
        QLabel { background: transparent; }
        QLabel#titleLabel {
            font-size: 28px;
            font-weight: bold;
            color: #ffffff;
        }
        QLabel#subtitleLabel {
            font-size: 13px;
            color: #8b8ba7;
            padding-bottom: 6px;
        }
        QLabel#sectionLabel {
            font-size: 16px;
            font-weight: bold;
            color: #b4a7ff;
            padding-top: 6px;
        }
        QLabel#statLabel {
            background-color: #252536;
            border: 1px solid #2e2e45;
            border-radius: 12px;
            padding: 14px;
        }
        QFrame#card {
            background-color: #252536;
            border: 1px solid #2e2e45;
            border-radius: 12px;
        }
        QComboBox, QSpinBox {
            background-color: #1e1e2e;
            border: 1px solid #44445c;
            border-radius: 8px;
            padding: 6px 12px;
            min-height: 22px;
        }
        QComboBox:hover, QSpinBox:hover { border-color: #7c5cff; }
        QComboBox::drop-down { border: none; width: 24px; }
        QComboBox QAbstractItemView {
            background-color: #252536;
            border: 1px solid #44445c;
            selection-background-color: #7c5cff;
        }
        QPushButton {
            background-color: #2f2f45;
            border: 1px solid #44445c;
            border-radius: 8px;
            padding: 8px 18px;
        }
        QPushButton:hover { background-color: #3a3a55; border-color: #7c5cff; }
        QPushButton#runButton {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #7c5cff, stop:1 #4f8dff);
            border: none;
            color: white;
            font-weight: bold;
            padding: 10px 28px;
        }
        QPushButton#runButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #9279ff, stop:1 #6ba0ff);
        }
        QTableWidget {
            background-color: #252536;
            alternate-background-color: #2a2a3c;
            gridline-color: #2e2e45;
            border: 1px solid #2e2e45;
            border-radius: 10px;
            selection-background-color: #4b3bb0;
            outline: 0;
        }
        QTableWidget::item { padding: 4px; }
        QHeaderView::section {
            background-color: #2f2f48;
            color: #b4a7ff;
            padding: 8px;
            border: none;
            font-weight: bold;
        }
        QScrollBar:vertical { background: #1e1e2e; width: 10px; margin: 0; }
        QScrollBar::handle:vertical {
            background: #44445c;
            border-radius: 5px;
            min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QToolTip {
            background-color: #2a2a3c;
            color: #e6e6f0;
            border: 1px solid #44445c;
            padding: 6px;
        }
    )QSS");
}