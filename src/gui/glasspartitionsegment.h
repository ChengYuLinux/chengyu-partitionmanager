// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "util/guihelpers.h"
#include <core/partition.h>
#include <gui/partwidget.h>
#include <util/capacity.h>
#include <QApplication>
#include <QPainter>
#include <QStyleOptionButton>

class GlassPartitionSegment final : public PartWidget
{
public:
    using PartWidget::PartWidget;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        auto *part = partition();
        if (!qApp->property("_chengyuGlassActive").toBool() || !part || part->isFileSystemNullptr()
            || part->capacity() <= 0 || part->roles().has(PartitionRole::Extended)) {
            PartWidget::paintEvent(event);
            return;
        }

        // Let the shared style render the glass, keeping the actual filesystem
        // color and space usage visible independently of the label palette.
        QPainter painter(this);
        QStyleOptionButton frame;
        frame.initFrom(this);
        frame.state.setFlag(QStyle::State_On, isActive());
        style()->drawControl(QStyle::CE_PushButtonBevel, &frame, &painter, this);

        const auto colors = GuiHelpers::fileSystemColorCodesFromSettings();
        const auto type = static_cast<size_t>(part->fileSystem().type());
        const QColor accent = type < colors.size() ? colors[type] : palette().highlight().color();
        const QRect track = rect().adjusted(3, height() - 6, -3, -3);
        if (track.isValid()) {
            QColor rail = accent;
            rail.setAlphaF(0.32);
            painter.fillRect(track, rail);
            if (part->used() >= 0 && !part->roles().has(PartitionRole::Unallocated)) {
                const qreal fraction = qBound(0.0, qreal(part->used()) / part->capacity(), 1.0);
                painter.fillRect(QRect(track.topLeft(), QSize(qRound(track.width() * fraction), track.height())), accent);
            }
        }
        const QString text = part->deviceNode().section(QLatin1Char('/'), -1) + QLatin1Char('\n') + Capacity::formatByteSize(part->capacity());
        const QRect area = rect().adjusted(4, 2, -4, -6);
        if (area.isValid() && area.height() >= fontMetrics().height()) {
            const auto label = area.height() >= 2 * fontMetrics().lineSpacing()
                ? text : text.section(QLatin1Char('\n'), 0, 0);
            const auto lines = label.split(QLatin1Char('\n'));
            QStringList visible;
            for (const auto &line : lines) {
                visible << fontMetrics().elidedText(line, Qt::ElideMiddle, area.width());
            }
            painter.setPen(palette().color(isActive() ? QPalette::HighlightedText : QPalette::WindowText));
            painter.drawText(area, Qt::AlignCenter, visible.join(QLatin1Char('\n')));
        }
    }
};
