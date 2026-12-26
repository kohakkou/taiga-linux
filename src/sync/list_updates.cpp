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

#include "list_updates.hpp"

#include <algorithm>
#include <ctime>
#include <ranges>

#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_utils.hpp"
#include "sync/queue.hpp"

namespace sync {

using anime::list::Entry;
using anime::list::Field;
using anime::list::Fields;

void saveEntry(Entry entry, const std::time_t time) {
  const auto previous = anime::db()->entry(entry.animeId);
  const int previousEpisodes = previous && !previous->pendingDelete ? previous->watchedEpisodes : 0;

  Fields dirty;
  if (previous && previous->pendingDelete) {
    // A removed entry that is saved again is added anew. Until the removal is sent, the service
    // still has the entry, so all of its fields are replaced.
    entry.id = previous->id;
    dirty = Field::Episode | Field::Score | Field::Status | Field::Rewatching |
            Field::RewatchedTimes | Field::DateStarted | Field::DateCompleted | Field::Notes;
  } else {
    const Entry baseline = previous ? *previous : Entry{.animeId = entry.animeId};
    if (baseline.watchedEpisodes != entry.watchedEpisodes) dirty |= Field::Episode;
    if (baseline.score != entry.score) dirty |= Field::Score;
    if (baseline.status != entry.status) dirty |= Field::Status;
    if (baseline.rewatching != entry.rewatching) dirty |= Field::Rewatching;
    if (baseline.rewatchedTimes != entry.rewatchedTimes) dirty |= Field::RewatchedTimes;
    if (baseline.dateStarted != entry.dateStarted) dirty |= Field::DateStarted;
    if (baseline.dateCompleted != entry.dateCompleted) dirty |= Field::DateCompleted;
    if (baseline.notes != entry.notes) dirty |= Field::Notes;
  }

  if (!dirty) return;

  entry.pendingDelete = false;
  entry.lastUpdated = time;
  anime::db()->updateEntry(entry);

  if ((dirty & Field::Episode) && entry.watchedEpisodes > previousEpisodes) {
    anime::history()->add(entry.animeId, entry.watchedEpisodes, entry.lastUpdated);
  }

  queue()->push(entry.animeId, dirty);
}

void changeWatchedEpisodes(const int animeId, const int number) {
  const auto* item = anime::db()->item(animeId);
  if (!item || number < 0) return;
  if (item->episodeCount > 0 && number > item->episodeCount) return;

  const auto* entry = anime::db()->entry(animeId);
  const int watched = anime::list::isInList(entry) ? entry->watchedEpisodes : 0;
  if (number == watched) return;

  if (number > watched) {
    saveEntry(anime::list::entryWithEpisodeWatched(*item, entry, number));
    return;
  }

  auto updated = *entry;
  updated.watchedEpisodes = number;
  saveEntry(updated);

  const auto isUndone = [&](const anime::HistoryItem& historyItem) {
    return historyItem.animeId == animeId && historyItem.episode == watched;
  };
  auto undone = anime::history()->items() | std::views::filter(isUndone);
  const auto it = std::ranges::max_element(undone, {}, &anime::HistoryItem::time);
  if (it != undone.end()) anime::history()->remove(it->id);
}

void removeEntry(const int animeId) {
  const auto entry = anime::db()->entry(animeId);
  if (!entry) return;

  auto updated = *entry;
  updated.pendingDelete = true;
  updated.lastUpdated = std::time(nullptr);

  anime::db()->updateEntry(updated);

  queue()->pushDelete(animeId);
}

}  // namespace sync
