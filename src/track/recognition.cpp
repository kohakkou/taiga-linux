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

#include "recognition.hpp"

#include <QFileInfo>
#include <anitomy.hpp>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/string.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "track/episode.hpp"
#include "track/recognition_cache.hpp"
#include "track/recognition_index.hpp"
#include "track/recognition_normalize.hpp"
#include "track/recognition_path.hpp"
#include "track/recognition_relations.hpp"
#include "track/recognition_validate.hpp"

namespace track::recognition {

namespace {

QString formatEpisodeRange(const std::pair<int, int>& range) {
  if (range.second > range.first) return u"%1-%2"_s.arg(range.first).arg(range.second);
  return QString::number(range.first);
}

// A fractional episode (e.g. `7.5`) is usually a recap or a special. Until relations can redirect
// them, they're moved into the title (e.g. `Title Episode 7.5`).
void moveFractionalEpisodeToTitle(Episode& episode) {
  const auto title = episode.element(anitomy::ElementKind::Title);
  const auto number = episode.element(anitomy::ElementKind::Episode);
  if (title.empty() || !number.contains('.')) return;

  episode.removeElements(anitomy::ElementKind::Title);
  episode.addElement(anitomy::ElementKind::Title, std::format("{} Episode {}", title, number));
  episode.removeElements(anitomy::ElementKind::Episode);
}

// Returns what a title is followed by in the database for the episode's season (e.g. ` Season 2`),
// or an empty string for the first season, which usually goes without a number.
std::string seasonSuffix(const Episode& episode) {
  const int season = toInt(episode.element(anitomy::ElementKind::Season));
  if (season < 2) return {};

  const int part = toInt(episode.element(anitomy::ElementKind::Part));
  if (part < 2) return std::format(" Season {}", season);

  return std::format(" Season {} Part {}", season, part);
}

std::optional<int> redirect(Episode& episode, const int id) {
  const auto range = episode.episodeNumberRange();
  if (!range) return std::nullopt;

  const auto redirection = findRedirection(id, *range);
  if (!redirection) return std::nullopt;

  qDebug() << u"Redirection: %1:%2 -> %3:%4"_s.arg(id)
                  .arg(formatEpisodeRange(*range))
                  .arg(redirection->id)
                  .arg(formatEpisodeRange(redirection->episodeRange));
  episode.setEpisodeNumberRange(redirection->episodeRange);
  return redirection->id;
}

// Looks for the anime of a later season. A short title (e.g. `ReZero`) is often known only for the
// first season, so the other titles of the anime it matches are tried as well.
std::optional<int> identifySeason(Episode& episode, const std::string& title,
                                  const std::string& suffix,
                                  const std::vector<TitleIndex::Match>& matches) {
  const auto find = [&](const std::string& title) -> std::optional<int> {
    if (title.empty()) return std::nullopt;

    for (const auto& match : cache()->find(normalize(title + suffix))) {
      const auto item = anime::db()->item(match.id);
      if (!item) continue;
      if (isValidEpisodeNumber(episode, *item)) return match.id;
      if (const auto id = redirect(episode, match.id)) return id;
    }

    return std::nullopt;
  };

  if (const auto id = find(title)) return id;

  for (const auto& match : matches) {
    const auto item = anime::db()->item(match.id);
    if (!item) continue;

    const auto& titles = item->titles;
    for (const auto& mainTitle : {titles.romaji, titles.english, titles.japanese}) {
      if (const auto id = find(mainTitle)) return id;
    }
    for (const auto& synonym : titles.synonyms) {
      if (const auto id = find(synonym)) return id;
    }
  }

  return std::nullopt;
}

}  // namespace

Episode parse(std::string_view input, const anitomy::Options options) {
  Episode episode;

  auto elements = anitomy::parse(input, options);
  episode.setElements(elements);
  moveFractionalEpisodeToTitle(episode);

  return episode;
}

Episode parseFileInfo(const QFileInfo& info, const anitomy::Options options) {
  const auto fileName = info.fileName().toStdString();

  Episode episode = track::recognition::parse(fileName, options);

  if (!episode.contains(anitomy::ElementKind::Title)) {
    const auto parsed = parseParentDirectories(info);
    if (!parsed.title.empty()) {
      episode.addElement(anitomy::ElementKind::Title, parsed.title);
    }
    if (!parsed.season.empty() && !episode.contains(anitomy::ElementKind::Season)) {
      episode.addElement(anitomy::ElementKind::Season, parsed.season);
    }
    moveFractionalEpisodeToTitle(episode);
  }

  return episode;
}

int identify(Episode& episode) {
  cache()->init();

  if (!isValidEpisodeType(episode)) return anime::kUnknownId;

  const auto title = episode.element(anitomy::ElementKind::Title);
  const auto matches = cache()->find(normalize(title));
  const auto suffix = seasonSuffix(episode);

  if (!suffix.empty()) {
    if (const auto id = identifySeason(episode, title, suffix, matches)) return *id;
  }

  for (const auto& match : matches) {
    const auto item = anime::db()->item(match.id);
    if (!item) continue;

    if (isValidEpisodeNumber(episode, *item)) {
      // A user-defined title is an explicit choice, so it applies to any season
      const bool isUserTitle = match.weight >= Cache::kUserTitleWeight;
      if (!isUserTitle && !isValidSeason(episode, *item)) continue;
      return match.id;
    }

    if (const auto id = redirect(episode, match.id)) return *id;
  }

  return anime::kUnknownId;
}

bool isVideoFile(const Episode& episode) {
  // This relies on Anitomy tagging `FileExtension` only for video
  // container extensions.
  return episode.contains(anitomy::ElementKind::FileExtension);
}

}  // namespace track::recognition
