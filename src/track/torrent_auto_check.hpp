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

#include <QObject>
#include <QSet>
#include <QString>

class QTimer;

namespace track::torrents {

class Feed;

// Checks the feed for new episodes from time to time, and downloads them if the user wants to.
class AutoCheck final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(AutoCheck)

public:
  explicit AutoCheck(QObject* parent);

  void init();
  void check();

signals:
  void newEpisodesFound(int count, bool isDownloading);

private:
  void applySettings();
  void onCheckFinished();

  QSet<QString> notified_;
  Feed* feed_ = nullptr;  // separate, so that it doesn't replace the torrents that are shown
  QTimer* timer_ = nullptr;
};

AutoCheck* autoCheck();

}  // namespace track::torrents
