#include "ganttwidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QToolTip>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <algorithm>

// Layout numbers shared by the drawing code and the mouse code
static const int MARGIN = 28;
static const int BAR_TOP = 46;
static const int BAR_HEIGHT = 72;
static const double POP_MS = 420;   // how long one block's pop lasts

GanttWidget::GanttWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(180);
    setMouseTracking(true);   // so we get mouse events without clicking

    // The animation is just a clock: it counts milliseconds from 0 upwards,
    // and every tick we store the time and redraw the chart
    animation = new QVariantAnimation(this);
    animation->setStartValue(0.0);
    animation->setEasingCurve(QEasingCurve::Linear);
    connect(animation, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) {
                elapsedMs = value.toDouble();
                update();
            });
}

// The color of each process (P1 = indigo, P2 = cyan, ...)
QColor GanttWidget::processColor(int id)
{
    static const QColor colors[] = {
        QColor("#6366f1"), QColor("#06b6d4"), QColor("#10b981"), QColor("#f59e0b"),
        QColor("#ec4899"), QColor("#8b5cf6"), QColor("#3b82f6"), QColor("#f97316")
    };
    return colors[(id - 1) % 8];
}

// Stores the blocks and starts the pop-in animation
void GanttWidget::setBlocks(const std::vector<GanttBlock> &newBlocks)
{
    blocks = newBlocks;
    hovered = -1;
    QToolTip::hideText();
    animation->stop();

    if (blocks.empty()) {
        elapsedMs = 1e9;
        update();
        return;
    }

    // Block i starts popping at i * staggerMs. With many blocks the delay
    // shrinks so the whole animation never takes much longer than ~3 seconds.
    int n = blocks.size();
    staggerMs = std::min(260.0, 2600.0 / n);
    double totalMs = (n - 1) * staggerMs + POP_MS + 50;

    elapsedMs = 0;
    animation->setEndValue(totalMs);
    animation->setDuration(int(totalMs));
    animation->start();
    update();
}

// How far along block number 'index' is: 0 = hidden, 1 = fully shown
double GanttWidget::blockProgress(int index) const
{
    double t = (elapsedMs - index * staggerMs) / POP_MS;
    return std::clamp(t, 0.0, 1.0);
}

// The rectangle (in pixels) that a block occupies
QRectF GanttWidget::blockRect(const GanttBlock &b) const
{
    int totalTime = blocks.back().end;
    double unit = double(width() - 2 * MARGIN) / totalTime;   // pixels per time unit
    return QRectF(MARGIN + b.start * unit, BAR_TOP, (b.end - b.start) * unit, BAR_HEIGHT);
}

// Qt calls this whenever the widget needs to be drawn
void GanttWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Dark rounded panel behind the chart
    painter.setPen(QColor("#2e2e45"));
    painter.setBrush(QColor("#181826"));
    painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 12, 12);

    if (blocks.empty()) {
        painter.setPen(QColor("#7c7c96"));
        painter.drawText(rect(), Qt::AlignCenter, "Run a simulation to see the Gantt chart");
        return;
    }

    int n = blocks.size();
    int totalTime = blocks.back().end;
    double unit = double(width() - 2 * MARGIN) / totalTime;

    QFont normalFont = painter.font();
    QFont boldFont = normalFont;
    boldFont.setBold(true);

    // Faint vertical grid lines (not too close together)
    int step = 1;
    while (unit * step < 24)
        step++;
    painter.setPen(QPen(QColor("#26263a"), 1));
    for (int t = 0; t <= totalTime; t += step) {
        double x = MARGIN + t * unit;
        painter.drawLine(QPointF(x, BAR_TOP - 12), QPointF(x, BAR_TOP + BAR_HEIGHT + 12));
    }

    double endX = MARGIN + totalTime * unit;
    double lastLabelX = -100;
    double labelY = BAR_TOP + BAR_HEIGHT + 12;

    for (int i = 0; i < n; i++) {
        double t = blockProgress(i);
        if (t <= 0)
            continue;   // this block has not popped in yet

        // The pop: the block grows from 55% to 100% size (with a small
        // overshoot because of the OutBack curve) and fades in
        double pop = QEasingCurve(QEasingCurve::OutBack).valueForProgress(t);
        double scale = 0.55 + 0.45 * pop;
        double opacity = std::min(1.0, t * 2.5);

        const GanttBlock &b = blocks[i];
        QRectF full = blockRect(b);
        QRectF box = full.adjusted(1.5, 0, -1.5, 0);   // small gap between blocks

        painter.save();
        painter.setOpacity(opacity);
        // Scale around the block's own center, not around the corner of the window
        painter.translate(box.center());
        painter.scale(scale, scale);
        painter.translate(-box.center());

        if (b.processId == -1) {
            // Idle time: dashed empty box
            painter.setPen(QPen(QColor("#4a4a66"), 1.5, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(box, 8, 8);
            painter.setFont(normalFont);
            painter.setPen(QColor("#7c7c96"));
            painter.drawText(box, Qt::AlignCenter, "Idle");
        } else {
            // Process block: rounded box with a top-to-bottom gradient
            QColor base = processColor(b.processId);
            QLinearGradient gradient(box.topLeft(), box.bottomLeft());
            gradient.setColorAt(0.0, base.lighter(120));
            gradient.setColorAt(1.0, base.darker(120));
            painter.setPen(Qt::NoPen);
            painter.setBrush(gradient);
            painter.drawRoundedRect(box, 8, 8);

            // White outline when the mouse is over this block
            if (i == hovered) {
                painter.setPen(QPen(Qt::white, 2));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(box, 8, 8);
            }

            painter.setFont(boldFont);
            painter.setPen(Qt::white);
            painter.drawText(box, Qt::AlignCenter, "P" + QString::number(b.processId));
        }
        painter.restore();

        // Start time under the block (skipped if it would overlap another label)
        if (full.left() - lastLabelX >= 26 && (endX - full.left() >= 26 || i == 0)) {
            painter.save();
            painter.setOpacity(opacity);
            painter.setFont(normalFont);
            painter.setPen(QColor("#8b8ba7"));
            painter.drawText(QRectF(full.left() - 20, labelY, 40, 20),
                             Qt::AlignCenter, QString::number(b.start));
            painter.restore();
            lastLabelX = full.left();
        }
    }

    // Final time under the right edge, shown together with the last block
    double lastOpacity = std::min(1.0, blockProgress(n - 1) * 2.5);
    if (lastOpacity > 0) {
        painter.setOpacity(lastOpacity);
        painter.setFont(normalFont);
        painter.setPen(QColor("#8b8ba7"));
        painter.drawText(QRectF(endX - 20, labelY, 40, 20),
                         Qt::AlignCenter, QString::number(totalTime));
    }
}

// Highlight the block under the mouse and show a tooltip with its details
void GanttWidget::mouseMoveEvent(QMouseEvent *event)
{
    int found = -1;
    // Only react once the pop-in animation has finished
    if (!blocks.empty() && animation->state() != QAbstractAnimation::Running) {
        for (int i = 0; i < (int)blocks.size(); i++) {
            if (blockRect(blocks[i]).contains(event->position())) {
                found = i;
                break;
            }
        }
    }

    if (found != hovered) {
        hovered = found;
        update();
    }

    if (found >= 0) {
        const GanttBlock &b = blocks[found];
        QString name = (b.processId == -1) ? "Idle" : "P" + QString::number(b.processId);
        QToolTip::showText(event->globalPosition().toPoint(),
                           name + ":  time " + QString::number(b.start) + " to " +
                               QString::number(b.end) + "  (" +
                               QString::number(b.end - b.start) + " units)", this);
    } else {
        QToolTip::hideText();
    }
}

void GanttWidget::leaveEvent(QEvent *)
{
    hovered = -1;
    update();
    QToolTip::hideText();
}