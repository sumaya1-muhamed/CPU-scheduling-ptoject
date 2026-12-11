#pragma once
#include <QMainWindow>

class QTableWidget;
class QComboBox;
class QSpinBox;
class QLabel;
class GanttWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);

private slots:
    void addRow();
    void removeRow();
    void runSimulation();
    void onAlgorithmChanged();

private:
    void applyStyle();

    QTableWidget *inputTable;
    QTableWidget *resultTable;
    QComboBox *algoBox;
    QSpinBox *quantumBox;
    QLabel *quantumLabel;
    QLabel *avgWaitingLabel;
    QLabel *avgTurnaroundLabel;
    GanttWidget *gantt;
};