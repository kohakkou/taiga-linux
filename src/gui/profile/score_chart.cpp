/**
 * Taiga
 * Copyright (C) 2010-2026, Eren Okka
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "score_chart.hpp"

#include <QPainter>
#include <algorithm>

#include "base/string.hpp"
#include "gui/utils/theme.hpp"

namespace gui {

ScoreChart::ScoreChart(QWidget* parent) : QWidget(parent) {
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void ScoreChart::setCounts(const std::array<int, 11>& counts) {
  counts_ = counts;
  update();
}

int ScoreChart::rowHeight() const {
  return fontMetrics().height() + 6;
}

QSize ScoreChart::sizeHint() const {
  return {360, rowHeight() * 10};
}

QSize ScoreChart::minimumSizeHint() const {
  return {200, rowHeight() * 10};
}

void ScoreChart::paintEvent(QPaintEvent*) {
  QPainter painter(this);

  const int labelWidth = fontMetrics().horizontalAdvance(u"00"_s) + 8;
  const int countWidth = fontMetrics().horizontalAdvance(u"00000"_s) + 8;
  const int maxBarWidth = std::min(width() - labelWidth - countWidth, 480);
  const int maxCount = std::max(1, std::ranges::max(counts_));

  for (int score = 10; score >= 1; --score) {
    const int top = (10 - score) * rowHeight();
    const int count = counts_.at(score);

    painter.setPen(palette().color(QPalette::WindowText));
    painter.drawText(QRect{0, top, labelWidth - 8, rowHeight()}, Qt::AlignRight | Qt::AlignVCenter,
                     QString::number(score));
    if (!count) continue;

    const int barWidth = std::max(1, maxBarWidth * count / maxCount);
    painter.fillRect(labelWidth, top + 2, barWidth, rowHeight() - 4, theme()->colors().progress);

    painter.setPen(theme()->colors().secondaryText);
    painter.drawText(QRect{labelWidth + barWidth + 8, top, countWidth, rowHeight()},
                     Qt::AlignLeft | Qt::AlignVCenter, QString::number(count));
  }
}

}  // namespace gui
