#include "gui/AttendanceGridWidget.h"

#include "gui/GuiHelpers.h"
#include "gui/Theme.h"

#include <QAction>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

#include <algorithm>

namespace attendance::gui {
namespace {

constexpr int kHeaderHeight = 54;
constexpr int kRowHeight = 44;
constexpr int kGroupWidth = 80;
constexpr int kNameWidth = 262;
constexpr int kCellWidth = 88;

constexpr int kCornerX = 14;
constexpr int kNameX = kGroupWidth + 16;

} // namespace

AttendanceGridWidget::AttendanceGridWidget(QWidget* parent)
    : QWidget(parent) {
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

quint64 AttendanceGridWidget::makeKey(int studentId, int lessonId) {
    return (static_cast<quint64>(static_cast<quint32>(studentId)) << 32) |
           static_cast<quint32>(lessonId);
}

void AttendanceGridWidget::setContent(const QVector<GridColumn>& columns,
                                      const QVector<GridRow>& rows) {
    columns_ = columns;
    rows_ = rows;
    hoverPosition_ = QPoint(-1, -1);
    updateGeometry();
    resize(sizeHint());
    update();
}

void AttendanceGridWidget::setStatuses(
    const QHash<quint64, AttendanceStatus>& statuses) {
    statuses_ = statuses;
    marked_.clear();
    for (auto it = statuses_.constBegin(); it != statuses_.constEnd(); ++it) {
        marked_.insert(it.key());
    }
    update();
}

void AttendanceGridWidget::setCellStatus(int studentId,
                                         int lessonId,
                                         int status) {
    const quint64 key = makeKey(studentId, lessonId);

    if (status < 0) {
        statuses_.remove(key);
        marked_.remove(key);
    } else {
        statuses_.insert(key, static_cast<AttendanceStatus>(status));
        marked_.insert(key);
    }

    // Repaint just this cell instead of the whole grid.
    for (int column = 0; column < columns_.size(); ++column) {
        if (columns_[column].lessonId != lessonId) {
            continue;
        }
        for (int row = 0; row < rows_.size(); ++row) {
            if (rows_[row].studentId == studentId) {
                update(cellRect(column, row));
                return;
            }
        }
    }
    update();
}

void AttendanceGridWidget::setReadOnly(bool readOnly) {
    readOnly_ = readOnly;
    setCursor(readOnly ? Qt::ArrowCursor : Qt::PointingHandCursor);
    update();
}

bool AttendanceGridWidget::hasData() const noexcept {
    return !columns_.isEmpty() && !rows_.isEmpty();
}

QSize AttendanceGridWidget::sizeHint() const {
    if (!hasData()) {
        return QSize(720, 210);
    }

    return QSize(kGroupWidth + kNameWidth + columns_.size() * kCellWidth,
                 kHeaderHeight + rows_.size() * kRowHeight);
}

QSize AttendanceGridWidget::minimumSizeHint() const {
    return sizeHint();
}

QRect AttendanceGridWidget::cellRect(int column, int row) const {
    return QRect(kGroupWidth + kNameWidth + column * kCellWidth,
                 kHeaderHeight + row * kRowHeight,
                 kCellWidth,
                 kRowHeight);
}

bool AttendanceGridWidget::cellAt(const QPoint& position,
                                  int& column,
                                  int& row) const {
    if (!hasData()) {
        return false;
    }
    if (position.y() < kHeaderHeight ||
        position.y() >= kHeaderHeight + rows_.size() * kRowHeight) {
        return false;
    }
    if (position.x() < kGroupWidth + kNameWidth) {
        return false;
    }

    column = (position.x() - kGroupWidth - kNameWidth) / kCellWidth;
    row = (position.y() - kHeaderHeight) / kRowHeight;

    if (column < 0 || column >= columns_.size() || row < 0 ||
        row >= rows_.size()) {
        return false;
    }
    return true;
}

AttendanceStatus AttendanceGridWidget::currentStatus(int column,
                                                     int row) const {
    const int studentId = rows_[row].studentId;
    const int lessonId = columns_[column].lessonId;
    const quint64 key = makeKey(studentId, lessonId);
    const auto iterator = statuses_.constFind(key);
    return iterator == statuses_.constEnd() ? AttendanceStatus::Present
                                            : iterator.value();
}

void AttendanceGridWidget::applyCycle(int column, int row) {
    if (readOnly_) {
        return;
    }

    const int studentId = rows_[row].studentId;
    const int lessonId = columns_[column].lessonId;
    const quint64 key = makeKey(studentId, lessonId);

    if (!marked_.contains(key)) {
        emit statusChangeRequested(studentId, lessonId,
                                   static_cast<int>(AttendanceStatus::Present));
        return;
    }

    switch (statuses_.value(key)) {
    case AttendanceStatus::Present:
        emit statusChangeRequested(
            studentId, lessonId,
            static_cast<int>(AttendanceStatus::AbsentUnexcused));
        break;
    case AttendanceStatus::AbsentUnexcused:
        emit statusChangeRequested(
            studentId, lessonId,
            static_cast<int>(AttendanceStatus::AbsentExcused));
        break;
    case AttendanceStatus::AbsentExcused:
        emit statusChangeRequested(studentId, lessonId, -1);
        break;
    }
}

void AttendanceGridWidget::showContextMenu(const QPoint& globalPosition,
                                           int column,
                                           int row) {
    if (readOnly_) {
        return;
    }

    const int studentId = rows_[row].studentId;
    const int lessonId = columns_[column].lessonId;
    const quint64 key = makeKey(studentId, lessonId);
    const bool marked = marked_.contains(key);

    QMenu menu(this);

    const auto addStatusAction = [&](const QString& title,
                                     AttendanceStatus status) {
        QAction* action = menu.addAction(title);
        action->setCheckable(true);
        action->setChecked(marked && statuses_.value(key) == status);
        connect(action, &QAction::triggered, this, [this, studentId, lessonId,
                                                    status]() {
            emit statusChangeRequested(studentId, lessonId,
                                       static_cast<int>(status));
        });
    };

    addStatusAction(QStringLiteral("Присутствовал"),
                    AttendanceStatus::Present);
    addStatusAction(QStringLiteral("Отсутствовал (уважительная причина)"),
                    AttendanceStatus::AbsentExcused);
    addStatusAction(QStringLiteral("Отсутствовал (неуважительная причина)"),
                    AttendanceStatus::AbsentUnexcused);

    menu.addSeparator();
    QAction* clearAction = menu.addAction(QStringLiteral("Снять отметку"));
    clearAction->setEnabled(marked);
    connect(clearAction, &QAction::triggered, this, [this, studentId, lessonId]() {
        emit statusChangeRequested(studentId, lessonId, -1);
    });

    menu.exec(globalPosition);
}

QString AttendanceGridWidget::tooltipFor(int column, int row) const {
    const auto& student = rows_[row];
    const auto& lesson = columns_[column];
    const quint64 key = makeKey(student.studentId, lesson.lessonId);
    const bool marked = marked_.contains(key);

    QString text = QStringLiteral("<b>%1</b><br>%2 · %3<br>%4")
                       .arg(student.fullName,
                            lesson.fullDate,
                            lesson.typeText,
                            lesson.discipline);
    if (!lesson.topic.isEmpty()) {
        text += QStringLiteral(" — ") + lesson.topic;
    }
    text += QStringLiteral("<br><br>Статус: <b>%1</b>")
                .arg(statusText(currentStatus(column, row), marked));
    if (!readOnly_) {
        text += QStringLiteral(
            "<br><span style='color:#9AA1A8'>ЛКМ — изменить, ПКМ — выбрать</span>");
    }
    return text;
}

void AttendanceGridWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    painter.fillRect(rect(), QColor(theme::cardBackground()));

    if (!hasData()) {
        paintEmptyState(painter);
        return;
    }

    paintHeader(painter);
    paintRows(painter);
}

void AttendanceGridWidget::paintHeader(QPainter& painter) const {
    const QRect headerRect(0, 0, width(), kHeaderHeight);

    QLinearGradient gradient(0, 0, 0, kHeaderHeight);
    gradient.setColorAt(0.0, QColor("#66C200"));
    gradient.setColorAt(1.0, QColor("#57AC00"));
    painter.fillRect(headerRect, gradient);

    QFont headerFont = font();
    headerFont.setPointSizeF(9.0);
    headerFont.setWeight(QFont::DemiBold);

    painter.setFont(headerFont);
    painter.setPen(QColor(255, 255, 255, 235));
    painter.drawText(QRect(kCornerX - 6, 0, kGroupWidth - 8, kHeaderHeight),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("Группа"));
    painter.drawText(QRect(kNameX - 6, 0, kNameWidth - 12, kHeaderHeight),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("Фамилия, имя"));

    QFont typeFont = font();
    typeFont.setPointSizeF(7.5);

    for (int column = 0; column < columns_.size(); ++column) {
        const QRect headerCell(kGroupWidth + kNameWidth + column * kCellWidth,
                               0,
                               kCellWidth,
                               kHeaderHeight);

        painter.setPen(QColor(255, 255, 255, 60));
        painter.drawLine(headerCell.topLeft(), headerCell.bottomLeft());

        painter.setFont(headerFont);
        painter.setPen(QColor(255, 255, 255, 245));
        painter.drawText(headerCell.adjusted(2, 8, -2, -kHeaderHeight / 2 + 2),
                         Qt::AlignHCenter | Qt::AlignBottom,
                         columns_[column].shortDate);

        painter.setFont(typeFont);
        painter.setPen(QColor(255, 255, 255, 200));
        painter.drawText(
            headerCell.adjusted(2, kHeaderHeight / 2 - 1, -2, -6),
            Qt::AlignHCenter | Qt::AlignTop,
            columns_[column].typeText);
    }
}

void AttendanceGridWidget::paintRows(QPainter& painter) const {
    QFont nameFont = font();
    nameFont.setPointSizeF(9.5);

    QFont groupFont = font();
    groupFont.setPointSizeF(8.5);

    for (int row = 0; row < rows_.size(); ++row) {
        const int top = kHeaderHeight + row * kRowHeight;
        const QRect rowRect(0, top, width(), kRowHeight);

        if (row % 2 == 1) {
            painter.fillRect(rowRect, QColor("#F7F8F9"));
        }

        painter.setPen(QColor("#EEF1F3"));
        painter.drawLine(0, top + kRowHeight - 1, width(), top + kRowHeight - 1);

        painter.setFont(groupFont);
        painter.setPen(QColor(theme::textMuted()));
        painter.drawText(QRect(12, top, kGroupWidth - 18, kRowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         rows_[row].group);

        painter.setFont(nameFont);
        painter.setPen(QColor(theme::text()));
        painter.drawText(QRect(kNameX, top, kNameWidth - 16, kRowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         rows_[row].fullName);

        for (int column = 0; column < columns_.size(); ++column) {
            const QRect cell = cellRect(column, row);
            const bool hovered =
                hoverPosition_.x() == column && hoverPosition_.y() == row;

            if (hovered && !readOnly_) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(theme::primarySoft()));
                painter.drawRect(cell.adjusted(3, 3, -3, -3));
            }

            const quint64 key =
                makeKey(rows_[row].studentId, columns_[column].lessonId);
            const bool marked = marked_.contains(key);

            paintStatusMark(painter, cell, statuses_.value(key), marked, hovered);
        }
    }
}

void AttendanceGridWidget::paintStatusMark(QPainter& painter,
                                           const QRect& cell,
                                           AttendanceStatus status,
                                           bool marked,
                                           bool hovered) const {
    constexpr int size = 16;
    const QPoint center = cell.center();
    const QRect mark(center.x() - size / 2, center.y() - size / 2, size, size);

    painter.setPen(Qt::NoPen);

    if (!marked) {
        painter.setBrush(QColor(theme::notMarked()));
        painter.drawRect(mark);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(theme::notMarkedBorder()), 1.2));
        painter.drawRect(mark.adjusted(0, 0, -1, -1));
        return;
    }

    QColor color = statusColor(status, true);
    if (hovered) {
        color = color.lighter(108);
    }

    painter.setBrush(color);
    painter.drawRect(mark);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(color.darker(112), 1.0));
    painter.drawRect(mark.adjusted(0, 0, -1, -1));
}

void AttendanceGridWidget::paintEmptyState(QPainter& painter) const {
    painter.setPen(QColor(theme::textMuted()));
    QFont messageFont = font();
    messageFont.setPointSizeF(10.5);
    painter.setFont(messageFont);

    const QString message =
        columns_.isEmpty()
            ? QStringLiteral("Нет занятий для выбранной группы и предмета")
            : QStringLiteral("В выбранной группе нет студентов");
    painter.drawText(rect().adjusted(24, 24, -24, -24),
                     Qt::AlignCenter,
                     message + QStringLiteral(
                                   "\n\nДобавьте данные в разделе «Занятия» "
                                   "или нажмите «Создать посещаемость»."));
}

void AttendanceGridWidget::mousePressEvent(QMouseEvent* event) {
    int column = -1;
    int row = -1;
    if (!cellAt(event->pos(), column, row)) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (event->button() == Qt::LeftButton) {
        applyCycle(column, row);
    } else if (event->button() == Qt::RightButton) {
        showContextMenu(event->globalPosition().toPoint(), column, row);
    }
}

void AttendanceGridWidget::mouseMoveEvent(QMouseEvent* event) {
    int column = -1;
    int row = -1;
    const bool overCell = cellAt(event->pos(), column, row);

    if (overCell) {
        if (hoverPosition_.x() != column || hoverPosition_.y() != row) {
            hoverPosition_ = QPoint(column, row);
            update();
        }
        QToolTip::showText(event->globalPosition().toPoint(),
                           tooltipFor(column, row),
                           this);
    } else {
        if (hoverPosition_.x() != -1 || hoverPosition_.y() != -1) {
            hoverPosition_ = QPoint(-1, -1);
            update();
        }
        QToolTip::hideText();
    }

    QWidget::mouseMoveEvent(event);
}

void AttendanceGridWidget::leaveEvent(QEvent* event) {
    if (hoverPosition_.x() != -1 || hoverPosition_.y() != -1) {
        hoverPosition_ = QPoint(-1, -1);
        update();
    }
    QToolTip::hideText();
    QWidget::leaveEvent(event);
}

} // namespace attendance::gui
