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

#include <QScrollArea>

class QLabel;
class QTimer;

namespace gui {

class ScoreChart;

// Statistics of the anime list
class ProfileWidget final : public QScrollArea {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(ProfileWidget)

public:
  ProfileWidget(QWidget* parent);

protected:
  void showEvent(QShowEvent* event) override;

private:
  void refresh();

  QLabel* animeCountLabel_ = nullptr;
  QLabel* episodeCountLabel_ = nullptr;
  QLabel* timeSpentLabel_ = nullptr;
  QLabel* timePlannedLabel_ = nullptr;
  QLabel* meanScoreLabel_ = nullptr;
  QLabel* scoreDeviationLabel_ = nullptr;
  QLabel* imagesLabel_ = nullptr;
  QLabel* torrentsLabel_ = nullptr;
  QTimer* refreshTimer_ = nullptr;
  ScoreChart* scoreChart_ = nullptr;
};

}  // namespace gui
