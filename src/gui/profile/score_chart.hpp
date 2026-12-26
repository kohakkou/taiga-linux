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

#pragma once

#include <QWidget>
#include <array>

namespace gui {

// Horizontal bars with the number of anime for each score
class ScoreChart final : public QWidget {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(ScoreChart)

public:
  ScoreChart(QWidget* parent);

  void setCounts(const std::array<int, 11>& counts);

  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

protected:
  void paintEvent(QPaintEvent* event) override;

private:
  int rowHeight() const;

  std::array<int, 11> counts_{};
};

}  // namespace gui
