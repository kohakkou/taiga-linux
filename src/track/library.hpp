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

#include <QFuture>
#include <QHash>
#include <QMap>
#include <QObject>
#include <QPromise>
#include <QString>
#include <QStringList>
#include <optional>

class QFileSystemWatcher;
class QTimer;

namespace track {

// Knows which episodes are in the library folders. Folders are read in another thread, and files
// are identified a few at a time, so that a large library doesn't block the application.
class Library final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(Library)

public:
  using Episodes = QMap<int, QString>;  // episode number -> file path

  struct Files {
    QStringList files;
    QStringList folders;
    bool hasUnfinished = false;  // files that are too small, but may still be downloading
  };

  explicit Library(QObject* parent);
  ~Library() override;

  // Follows the settings and the database, and scans the folders if enabled
  void init();
  void scan();
  bool isScanning() const;

  Episodes episodes(int animeId) const;
  bool isAvailable(int animeId, int number) const;
  // Whether the episode after the user's progress is available
  bool isNextEpisodeAvailable(int animeId) const;
  // Path of an episode that still exists
  std::optional<QString> episodePath(int animeId, int number) const;

signals:
  void scanStarted();
  void scanFinished(int episodeCount);
  void animeChanged(int animeId);

private:
  void onFilesListed(const Files& files);
  void identify();
  void identifyNext();
  void finish();
  void updateWatcher();

  QHash<int, Episodes> episodes_;
  Files files_;
  QFuture<Files> future_;

  QHash<int, Episodes> identified_;
  qsizetype nextFile_ = 0;

  bool isListing_ = false;
  bool isScanPending_ = false;

  QTimer* identifyTimer_ = nullptr;
  QTimer* periodicTimer_ = nullptr;
  QTimer* refreshTimer_ = nullptr;
  QTimer* scanTimer_ = nullptr;
  QFileSystemWatcher* watcher_ = nullptr;
};

Library* library();

}  // namespace track
