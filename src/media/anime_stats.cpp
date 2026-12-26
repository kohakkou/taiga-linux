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

#include "anime_stats.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_utils.hpp"
#include "media/anime_utils.hpp"

namespace anime {

Stats calculateStats() {
  Stats stats;
  std::vector<int> scores;

  for (const auto& entry : db()->entries()) {
    const auto* item = db()->item(entry.animeId);
    if (!item || !list::isInList(&entry)) continue;

    const std::chrono::minutes episodeLength{estimateEpisodeLength(*item)};
    const int watched =
        entry.watchedEpisodes + (entry.rewatchedTimes * std::max(0, item->episodeCount));

    ++stats.animeCount;
    stats.episodeCount += watched;
    stats.timeSpent += episodeLength * watched;

    if (entry.status != list::Status::Completed && entry.status != list::Status::Dropped) {
      const int total =
          estimateEpisodeCount(*item, std::max(0, list::lastEpisodeNumber(*item, &entry)));
      stats.timePlanned += episodeLength * std::max(0, total - entry.watchedEpisodes);
    }

    if (entry.score > 0) {
      scores.push_back(entry.score);
      ++stats.scoreCounts[std::clamp(entry.score / 10, 0, 10)];
    }
  }

  stats.scoredCount = static_cast<int>(scores.size());
  if (!scores.empty()) {
    const auto count = static_cast<double>(scores.size());
    const auto mean = std::ranges::fold_left(scores, 0.0, std::plus{}) / count;
    const auto sumOfSquares =
        std::ranges::fold_left(scores, 0.0, [mean](const double sum, const int score) {
          return sum + ((score - mean) * (score - mean));
        });
    stats.meanScore = mean;
    stats.scoreDeviation = std::sqrt(sumOfSquares / count);
  }

  return stats;
}

}  // namespace anime
