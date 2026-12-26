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

#include "episode_progress.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QLocale>
#include <QStringList>
#include <algorithm>
#include <cmath>

#include "base/string.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_utils.hpp"
#include "media/anime_utils.hpp"

namespace gui {

namespace {

constexpr int kSegmentHeight = 3;
constexpr int kMinButtonBarWidth = 60;

// How much of the bar is used if the number of episodes can't even be estimated
constexpr double kUnknownCountRatio = 0.8;
constexpr double kNextEpisodeRatio = 0.825;
constexpr double kUnwatchedEpisodesRatio = 0.85;

QString tr(const char* text) {
  return QCoreApplication::translate("gui::EpisodeProgress", text);
}

}  // namespace

ProgressSegments progressSegments(const QRect& bar, const anime::Details& item,
                                  const anime::list::Entry& entry,
                                  const QMap<int, QString>& availableEpisodes) {
  const int last = std::max(0, anime::list::lastEpisodeNumber(item, &entry));
  const int total = anime::estimateEpisodeCount(item, last);
  const int count = total > 0 ? total : last;
  if (count <= 0) return {};

  const double usedWidth = total > 0 ? bar.width() : bar.width() * kUnknownCountRatio;
  const auto position = [&](const int episodes) {
    return static_cast<int>(std::lround(usedWidth * std::min(episodes, count) / count));
  };
  const auto segment = [&bar](const int from, const int to) {
    return QRect{bar.left() + from, bar.bottom() - kSegmentHeight + 1, to - from, kSegmentHeight};
  };

  ProgressSegments segments;

  const int watchedEnd = position(entry.watchedEpisodes);
  const int airedEnd = total <= 0 && last > entry.watchedEpisodes
                           ? static_cast<int>(bar.width() * kUnwatchedEpisodesRatio)
                           : position(last);
  if (airedEnd > watchedEnd) segments.aired = segment(watchedEnd, airedEnd);

  // Keys are sorted, so adjacent episodes follow each other.
  for (auto it = availableEpisodes.keyBegin(); it != availableEpisodes.keyEnd();) {
    const int first = *it++;
    int previous = first;
    for (; it != availableEpisodes.keyEnd() && *it == previous + 1; ++it) previous = *it;

    if (previous < 1 || first > count) continue;
    const int from = position(std::max(first, 1) - 1);
    // Make sure that an episode is visible, no matter how many there are.
    const int to = std::max(position(previous), from + 1);
    segments.available.append(segment(from, to));
  }

  // The next episode may have been released before we know that it has aired.
  const int next = entry.watchedEpisodes + 1;
  if (total <= 0 && next > count && availableEpisodes.contains(next)) {
    segments.available.append(
        segment(watchedEnd, static_cast<int>(bar.width() * kNextEpisodeRatio)));
  }

  return segments;
}

ProgressButtons progressButtons(const QRect& bar, const anime::Details& item,
                                const anime::list::Entry* entry) {
  using anime::list::Status;

  if (!anime::list::isInList(entry) || bar.width() < kMinButtonBarWidth) return {};
  if (entry->status == Status::Dropped) return {};
  if (entry->status == Status::Completed && !entry->rewatching) return {};

  const QSize size{bar.height(), bar.height()};

  ProgressButtons buttons;
  if (entry->watchedEpisodes > 0) {
    buttons.decrement = QRect{bar.topLeft(), size};
  }
  if (item.episodeCount <= 0 || entry->watchedEpisodes < item.episodeCount) {
    buttons.increment = QRect{QPoint{bar.right() - size.width() + 1, bar.top()}, size};
  }
  return buttons;
}

QString availableEpisodesText(const anime::Details& item, const anime::list::Entry* entry,
                              const QMap<int, QString>& availableEpisodes) {
  const int lastAired = std::max(0, anime::list::lastEpisodeNumber(item, entry));
  const int lastAvailable = availableEpisodes.isEmpty() ? 0 : availableEpisodes.lastKey();
  const int last = std::max(lastAired, lastAvailable);

  QStringList lines;

  if (last > 0) {
    QStringList missing;
    int missingCount = 0;
    for (int number = 1; number <= last; ++number) {
      if (availableEpisodes.contains(number)) continue;
      const int first = number;
      while (number < last && !availableEpisodes.contains(number + 1)) ++number;
      missingCount += number - first + 1;
      missing += number > first ? u"#%1-%2"_s.arg(first).arg(number) : u"#%1"_s.arg(first);
    }

    if (missingCount == last) {
      lines += tr("All episodes are missing");
    } else if (missing.isEmpty()) {
      lines += tr("All episodes are in library folders");
    } else {
      lines += tr("In library folders: %1 of %2").arg(last - missingCount).arg(last);
      lines += tr("Missing: %1").arg(missing.join(u", "_s));
    }
  }

  if (!anime::isFinishedAiring(item)) {
    if (item.nextEpisodeTime > QDateTime::currentSecsSinceEpoch()) {
      const auto time = QDateTime::fromSecsSinceEpoch(item.nextEpisodeTime);
      lines += tr("Episode #%1 airing %2")
                   .arg(item.lastAiredEpisode + 1)
                   .arg(QLocale::system().toString(time, u"dddd HH:mm"_s));
    } else if (lastAired > (entry ? entry->watchedEpisodes : 0)) {
      lines += tr("Aired: #%1 (estimated)").arg(lastAired);
    }
  }

  return lines.join(u'\n');
}

}  // namespace gui
