#pragma once
#include <QWidget>
#include <QColor>
#include <vector>
#include "Results.h"

class QVariantAnimation;

class GanttWidget : public QWidget
{
public:
    explicit GanttWidget(QWidget *parent = nullptr);
    void setBlocks(const std::vector<GanttBlock> &newBlocks);

    // One fixed color per process, also used by the tables
    static QColor processColor(int id);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRectF blockRect(const GanttBlock &b) const;
    double blockProgress(int index) const;   // 0 = not shown yet, 1 = fully popped in

    std::vector<GanttBlock> blocks;
    QVariantAnimation *animation;   // a clock that counts milliseconds
    double elapsedMs = 1e9;         // time since the animation started
    double staggerMs = 200;         // delay between one block and the next
    int hovered = -1;               // index of the block under the mouse
};