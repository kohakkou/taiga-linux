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

#include "library.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QSet>
#include <QTimer>
#include <QtConcurrentRun>
#include <chrono>
#include <ranges>

#include "base/log.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list_utils.hpp"
#include "taiga/settings_store.hpp"
#include "track/episode.hpp"
#include "track/recognition.hpp"
#include "track/settings.hpp"

namespace track {

namespace {

using namespace std::chrono_literals;

constexpr auto kPeriodicInterval = 30min;
constexpr auto kRefreshDelay = 1s;
constexpr auto kWatcherDelay = 2s;
constexpr auto kUnfinishedInterval = 1min;
constexpr auto kUnfinishedMaxAge = 1h;
constexpr qint64 kIdentifyBudgetMs = 10;

// Runs in another thread, so it must not use settings or the database.
void listFiles(QPromise<Library::Files>& promise, const QStringList& roots, const qint64 minSize) {
  Library::Files result;
  const auto recent = QDateTime::currentDateTime().addDuration(-kUnfinishedMaxAge);

  for (const auto& root : roots) {
    if (!QFileInfo{root}.isDir()) continue;
    result.folders.append(root);

    QDirIterator it{root, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories};
    while (it.hasNext()) {
      if (promise.isCanceled()) return;
      const auto info = it.nextFileInfo();

      if (info.isDir()) {
        if (!info.isSymLink()) result.folders.append(info.filePath());
      } else if (info.size() >= minSize) {
        result.files.append(info.filePath());
      } else if (info.lastModified() > recent) {
        result.hasUnfinished = true;
      }
    }
  }

  promise.addResult(std::move(result));
}

std::optional<std::pair<int, int>> episodeRange(const Episode& episode, const int animeId) {
  if (const auto range = episode.episodeNumberRange()) return range;
  // Movies and other single-episode anime usually don't have a number.
  const auto* item = anime::db()->item(animeId);
  if (item && item->episodeCount == 1) return std::pair{1, 1};
  return std::nullopt;
}

}  // namespace

Library::Library(QObject* parent)
    : QObject{parent},
      identifyTimer_{new QTimer{this}},
      periodicTimer_{new QTimer{this}},
      refreshTimer_{new QTimer{this}},
      scanTimer_{new QTimer{this}} {
  connect(identifyTimer_, &QTimer::timeout, this, &Library::identifyNext);

  periodicTimer_->setInterval(kPeriodicInterval);
  connect(periodicTimer_, &QTimer::timeout, this, &Library::scan);

  refreshTimer_->setSingleShot(true);
  refreshTimer_->setInterval(kRefreshDelay);
  connect(refreshTimer_, &QTimer::timeout, this, &Library::identify);

  scanTimer_->setSingleShot(true);
  connect(scanTimer_, &QTimer::timeout, this, &Library::scan);
}

Library::~Library() {
  future_.cancel();
}

void Library::init() {
  // The thread pool is waited for on exit, before this object is deleted.
  connect(qApp, &QCoreApplication::aboutToQuit, this, [this] { future_.cancel(); });

  // New titles can identify files that weren't before.
  const auto refresh = [this] {
    if (!files_.files.isEmpty()) refreshTimer_->start();
  };
  connect(anime::db(), &anime::Database::itemUpdated, this, refresh);
  connect(anime::db(), &anime::Database::itemDeleted, this, refresh);

  const auto* store = taiga::settingsStore();
  store->observe(this, {settings::kLibraryFolders, settings::kLibraryMinFileSize},
                 [this] { scan(); });
  store->observe(this, {settings::kLibraryWatchFolders}, [this] { updateWatcher(); });

  updateWatcher();
  if (settings::libraryScanOnStartup()) scan();
}

void Library::scan() {
  if (isListing_) {
    isScanPending_ = true;
    return;
  }

  scanTimer_->stop();
  isListing_ = true;
  emit scanStarted();

  const auto roots =
      settings::libraryFolders() |
      std::views::transform([](const auto& s) { return QString::fromStdString(s); }) |
      std::ranges::to<QStringList>();

  future_ = QtConcurrent::run(listFiles, roots, settings::libraryMinFileSize());
  future_.then(this, [this](const Files& files) { onFilesListed(files); });
}

bool Library::isScanning() const {
  return isListing_ || identifyTimer_->isActive();
}

Library::Episodes Library::episodes(const int animeId) const {
  return episodes_.value(animeId);
}

bool Library::isAvailable(const int animeId, const int number) const {
  const auto it = episodes_.constFind(animeId);
  return it != episodes_.cend() && it->contains(number);
}

bool Library::isNextEpisodeAvailable(const int animeId) const {
  const auto* entry = anime::db()->entry(animeId);
  if (!anime::list::isInList(entry)) return false;
  return isAvailable(animeId, entry->watchedEpisodes + 1);
}

std::optional<QString> Library::episodePath(const int animeId, const int number) const {
  auto path = episodes(animeId).value(number);
  if (path.isEmpty() || !QFileInfo::exists(path)) return std::nullopt;
  return path;
}

void Library::onFilesListed(const Files& files) {
  isListing_ = false;

  if (isScanPending_) {
    isScanPending_ = false;
    scan();
    return;
  }

  files_ = files;
  updateWatcher();

  // Writing to a file doesn't change its folder, so there's no notification when it's complete.
  if (files_.hasUnfinished) scanTimer_->start(kUnfinishedInterval);

  identify();
}

void Library::identify() {
  if (isListing_) return;  // will be identified when files are listed

  identified_.clear();
  nextFile_ = 0;
  identifyTimer_->start(0);
}

void Library::identifyNext() {
  QElapsedTimer elapsed;
  elapsed.start();

  while (nextFile_ < files_.files.size()) {
    if (elapsed.elapsed() >= kIdentifyBudgetMs) return;  // continue in the next iteration

    const auto& path = files_.files.at(nextFile_++);

    auto episode = recognition::parseFileInfo(QFileInfo{path});
    if (!recognition::isVideoFile(episode)) continue;

    const int animeId = recognition::identify(episode);
    if (animeId == anime::kUnknownId) continue;

    const auto range = episodeRange(episode, animeId);
    if (!range || range->second - range->first > anime::kMaxEpisodeCount) continue;

    auto& episodes = identified_[animeId];
    for (int number = range->first; number <= range->second; ++number) {
      if (!episodes.contains(number)) episodes.insert(number, path);
    }
  }

  finish();
}

void Library::finish() {
  identifyTimer_->stop();

  const auto previous = std::exchange(episodes_, std::exchange(identified_, {}));

  QSet<int> changed;
  int count = 0;
  for (const auto& [id, episodes] : episodes_.asKeyValueRange()) {
    count += static_cast<int>(episodes.size());
    if (previous.value(id) != episodes) changed.insert(id);
  }
  for (const auto& id : previous.keys()) {
    if (!episodes_.contains(id)) changed.insert(id);
  }

  for (const int id : changed) {
    emit animeChanged(id);
  }
  emit scanFinished(count);
}

void Library::updateWatcher() {
  const bool isEnabled = settings::libraryWatchFolders();

  // Without notifications, look for changes from time to time.
  if (isEnabled) {
    periodicTimer_->stop();
  } else if (!periodicTimer_->isActive()) {
    periodicTimer_->start();
  }

  if (!isEnabled) {
    delete watcher_;
    watcher_ = nullptr;
    return;
  }

  if (!watcher_) {
    watcher_ = new QFileSystemWatcher{this};
    connect(watcher_, &QFileSystemWatcher::directoryChanged, this,
            [this] { scanTimer_->start(kWatcherDelay); });
  }

  const auto watchedFolders = watcher_->directories();
  const QSet<QString> watched{watchedFolders.begin(), watchedFolders.end()};
  const QSet<QString> wanted{files_.folders.begin(), files_.folders.end()};

  if (const auto removed = watched - wanted; !removed.isEmpty()) {
    watcher_->removePaths(removed.values());
  }
  if (const auto added = wanted - watched; !added.isEmpty()) {
    const auto failed = watcher_->addPaths(added.values());
    if (!failed.isEmpty()) qWarning() << "Cannot watch" << failed.size() << "library folders";
  }
}

Library* library() {
  static auto instance = new Library{qApp};
  return instance;
}

}  // namespace track
