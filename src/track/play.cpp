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

#include "play.hpp"

#include <QDesktopServices>
#include <QList>
#include <QProcess>
#include <QRandomGenerator>
#include <QUrl>
#include <algorithm>
#include <ranges>

#include "base/log.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list_utils.hpp"
#include "track/library.hpp"
#include "track/scanner.hpp"
#include "track/settings.hpp"

namespace track {

namespace {

bool openFile(const QString& path) {
  qDebug() << "Found file:" << path;

  const auto player = QString::fromStdString(settings::mediaPlayer());
  if (player.isEmpty()) return QDesktopServices::openUrl(QUrl::fromLocalFile(path));

  if (!QProcess::startDetached(player, {path})) {
    qWarning() << "Cannot start media player:" << player;
    return false;
  }
  return true;
}

}  // namespace

bool playEpisode(int animeId, int number) {
  if (const auto path = library()->episodePath(animeId, number)) return openFile(*path);

  for (const auto& folder : settings::libraryFolders()) {
    const auto episodePath = findEpisode(QString::fromStdString(folder), animeId, number);
    if (episodePath) {
      return openFile(*episodePath);
    }
  }

  qDebug() << "Not found:" << animeId << "episode" << number;

  return false;
}

std::optional<int> playNextEpisodeOfLastWatched() {
  const auto isCandidate = [](const anime::HistoryItem& historyItem) {
    const auto* entry = anime::db()->entry(historyItem.animeId);
    return anime::list::isInList(entry) && entry->status != anime::list::Status::Completed;
  };
  auto candidates = anime::history()->items() | std::views::filter(isCandidate);
  const auto it = std::ranges::max_element(candidates, {}, &anime::HistoryItem::time);
  if (it == candidates.end()) return std::nullopt;

  const int animeId = it->animeId;
  const auto number = nextEpisodeNumber(animeId);
  if (!number || !playEpisode(animeId, *number)) return std::nullopt;
  return animeId;
}

std::optional<int> playRandomAnime() {
  using anime::list::Status;

  QList<int> ids;
  for (const auto& entry : anime::db()->entries()) {
    if (entry.status == Status::Completed || entry.status == Status::Dropped) continue;
    if (library()->isNextEpisodeAvailable(entry.animeId)) ids.append(entry.animeId);
  }
  std::ranges::shuffle(ids, *QRandomGenerator::global());

  for (const int id : ids) {
    const auto number = nextEpisodeNumber(id);
    if (number && playEpisode(id, *number)) return id;
  }
  return std::nullopt;
}

std::optional<int> nextEpisodeNumber(int animeId) {
  const auto item = anime::db()->item(animeId);
  if (!item) return std::nullopt;

  const auto entry = anime::db()->entry(animeId);
  const int watchedEpisodes = entry ? entry->watchedEpisodes : 0;

  int number = watchedEpisodes + 1;

  // Replay first episode for completed anime.
  if (item->episodeCount > 0 && number > item->episodeCount) {
    number = 1;
  }

  return number;
}

std::optional<int> randomEpisodeNumber(int animeId) {
  const auto item = anime::db()->item(animeId);
  if (!item) return std::nullopt;

  const auto entry = anime::db()->entry(animeId);
  const int watchedEpisodes = entry ? entry->watchedEpisodes : 0;

  // Avoid spoiling unwatched episodes, unless the series is completed.
  // `watchedEpisodes < episodeCount` can be true if rewatching.
  const bool completed = entry && entry->status == anime::list::Status::Completed;
  int maxEpisode = watchedEpisodes + 1;
  if (completed) {
    maxEpisode = item->episodeCount > 0 ? item->episodeCount : watchedEpisodes;
  }

  // Clamp to the known episode count, if any.
  if (item->episodeCount > 0) {
    maxEpisode = std::min(maxEpisode, item->episodeCount);
  }

  if (maxEpisode < 1) return std::nullopt;

  return QRandomGenerator::global()->bounded(1, maxEpisode + 1);
}

}  // namespace track
