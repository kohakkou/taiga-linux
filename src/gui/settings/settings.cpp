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

#include "settings.hpp"

#include <QString>
#include <algorithm>
#include <array>
#include <utility>

#include "base/string.hpp"
#include "taiga/settings_store.hpp"

namespace gui::settings {

namespace {

constexpr std::array<std::pair<ListAction, const char*>, 6> kListActions{{
    {ListAction::Nothing, "nothing"},
    {ListAction::Edit, "edit"},
    {ListAction::OpenFolder, "openFolder"},
    {ListAction::PlayNextEpisode, "playNextEpisode"},
    {ListAction::Details, "details"},
    {ListAction::AnimePage, "animePage"},
}};

ListAction readAction(const QLatin1StringView key, const ListAction defaultAction) {
  const auto slug = taiga::settingsStore()->value(key).toString().toStdString();
  const auto it = std::ranges::find(kListActions, slug,
                                    [](const auto& pair) { return std::string{pair.second}; });
  return it != kListActions.end() ? it->first : defaultAction;
}

void writeAction(const QLatin1StringView key, const ListAction action) {
  const auto it =
      std::ranges::find(kListActions, action, &decltype(kListActions)::value_type::first);
  if (it != kListActions.end()) {
    taiga::settingsStore()->setValue(key, std::string{it->second});
  }
}

}  // namespace

bool closeToTray() {
  return taiga::settingsStore()->value(kCloseToTray, true).toBool();
}

Qt::ColorScheme colorScheme() {
  const auto scheme = taiga::settingsStore()->value(kColorScheme, u"system"_s).toString();
  if (scheme == u"light") return Qt::ColorScheme::Light;
  if (scheme == u"dark") return Qt::ColorScheme::Dark;
  return Qt::ColorScheme::Unknown;
}

std::vector<std::string> externalLinks() {
  if (taiga::settingsStore()->value(kExternalLinks).isValid()) {
    return taiga::settingsStore()->stringList(kExternalLinks);
  }
  return {
      "MALgraph|https://anime.plus/",
      "-",
      "AniChart|https://anichart.net/airing",
      "Monthly.moe|https://www.monthly.moe/weekly",
      "Senpai Anime Charts|https://www.senpai.moe/?mode=calendar",
      "-",
      "Anime Scene Search Engine|https://trace.moe/",
      "Anime Streaming Search Engine|https://because.moe/",
  };
}

bool hideNsfw() {
  return taiga::settingsStore()->value(kHideNsfw, true).toBool();
}

ListAction listDoubleClickAction() {
  return readAction(kListDoubleClickAction, ListAction::Details);
}

bool listHighlightNewEpisodes() {
  return taiga::settingsStore()->value(kListHighlightNewEpisodes, true).toBool();
}

bool listHighlightedOnTop() {
  return taiga::settingsStore()->value(kListHighlightedOnTop, false).toBool();
}

ListAction listMiddleClickAction() {
  return readAction(kListMiddleClickAction, ListAction::PlayNextEpisode);
}

bool listShowAiredEpisodes() {
  return taiga::settingsStore()->value(kListShowAiredEpisodes, true).toBool();
}

bool listShowAvailableEpisodes() {
  return taiga::settingsStore()->value(kListShowAvailableEpisodes, true).toBool();
}

bool notifyNotRecognized() {
  return taiga::settingsStore()->value(kNotifyNotRecognized, true).toBool();
}

bool notifyRecognized() {
  return taiga::settingsStore()->value(kNotifyRecognized, true).toBool();
}

bool startInTray() {
  return taiga::settingsStore()->value(kStartInTray, false).toBool();
}

std::string style() {
  // Fusion looks the same everywhere, and is the only style that our stylesheet supports.
  return taiga::settingsStore()->value(kStyle, u"fusion"_s).toString().toStdString();
}

void setCloseToTray(const bool enabled) {
  taiga::settingsStore()->setValue(kCloseToTray, enabled);
}

void setColorScheme(const Qt::ColorScheme scheme) {
  const auto slug = [scheme] -> std::string {
    switch (scheme) {
      default:
      case Qt::ColorScheme::Unknown:
        return "system";
      case Qt::ColorScheme::Light:
        return "light";
      case Qt::ColorScheme::Dark:
        return "dark";
    }
  }();
  taiga::settingsStore()->setValue(kColorScheme, slug);
}

void setExternalLinks(const std::vector<std::string>& links) {
  taiga::settingsStore()->setStringList(kExternalLinks, links);
}

void setHideNsfw(const bool enabled) {
  taiga::settingsStore()->setValue(kHideNsfw, enabled);
}

void setListDoubleClickAction(const ListAction action) {
  writeAction(kListDoubleClickAction, action);
}

void setListHighlightNewEpisodes(const bool enabled) {
  taiga::settingsStore()->setValue(kListHighlightNewEpisodes, enabled);
}

void setListHighlightedOnTop(const bool enabled) {
  taiga::settingsStore()->setValue(kListHighlightedOnTop, enabled);
}

void setListMiddleClickAction(const ListAction action) {
  writeAction(kListMiddleClickAction, action);
}

void setListShowAiredEpisodes(const bool enabled) {
  taiga::settingsStore()->setValue(kListShowAiredEpisodes, enabled);
}

void setListShowAvailableEpisodes(const bool enabled) {
  taiga::settingsStore()->setValue(kListShowAvailableEpisodes, enabled);
}

void setNotifyNotRecognized(const bool enabled) {
  taiga::settingsStore()->setValue(kNotifyNotRecognized, enabled);
}

void setNotifyRecognized(const bool enabled) {
  taiga::settingsStore()->setValue(kNotifyRecognized, enabled);
}

void setStartInTray(const bool enabled) {
  taiga::settingsStore()->setValue(kStartInTray, enabled);
}

void setStyle(const std::string& style) {
  taiga::settingsStore()->setValue(kStyle, style);
}

}  // namespace gui::settings
