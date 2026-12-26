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

#include <array>
#include <chrono>

namespace anime {

// Statistics of the anime list
struct Stats {
  int animeCount = 0;
  int episodeCount = 0;  // including rewatches
  std::chrono::minutes timeSpent{0};
  std::chrono::minutes timePlanned{0};  // to finish everything that isn't completed or dropped
  int scoredCount = 0;
  double meanScore = 0.0;  // out of 100, as the other scores
  double scoreDeviation = 0.0;
  std::array<int, 11> scoreCounts{};  // by tens, e.g. 80-89 is at index 8
};

Stats calculateStats();

}  // namespace anime
