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

#include <QLatin1StringView>
#include <Qt>
#include <string>
#include <vector>

// Settings that gui owns, stored in settings.json
namespace gui::settings {

inline constexpr QLatin1StringView kCloseToTray{"app.closeToTray"};
inline constexpr QLatin1StringView kColorScheme{"app.colorScheme"};
inline constexpr QLatin1StringView kExternalLinks{"app.externalLinks"};
inline constexpr QLatin1StringView kHideNsfw{"app.hideNsfw"};
inline constexpr QLatin1StringView kListDoubleClickAction{"list.doubleClickAction"};
inline constexpr QLatin1StringView kListHighlightNewEpisodes{"list.highlightNewEpisodes"};
inline constexpr QLatin1StringView kListHighlightedOnTop{"list.highlightedOnTop"};
inline constexpr QLatin1StringView kListMiddleClickAction{"list.middleClickAction"};
inline constexpr QLatin1StringView kListShowAiredEpisodes{"list.showAiredEpisodes"};
inline constexpr QLatin1StringView kListShowAvailableEpisodes{"list.showAvailableEpisodes"};
inline constexpr QLatin1StringView kNotifyNotRecognized{"app.notifyNotRecognized"};
inline constexpr QLatin1StringView kNotifyRecognized{"app.notifyRecognized"};
inline constexpr QLatin1StringView kStartInTray{"app.startInTray"};
inline constexpr QLatin1StringView kStyle{"app.style"};

inline constexpr QLatin1StringView kStyleSystem{"system"};

// What clicking an anime in the list does
enum class ListAction {
  Nothing,
  Edit,
  OpenFolder,
  PlayNextEpisode,
  Details,
  AnimePage,
};

bool closeToTray();
Qt::ColorScheme colorScheme();
std::vector<std::string> externalLinks();  // in "Name|URL" format, or "-" for a separator
bool hideNsfw();
ListAction listDoubleClickAction();
bool listHighlightNewEpisodes();
bool listHighlightedOnTop();
ListAction listMiddleClickAction();
bool listShowAiredEpisodes();
bool listShowAvailableEpisodes();
bool notifyNotRecognized();
bool notifyRecognized();
bool startInTray();
std::string style();

void setCloseToTray(bool enabled);
void setColorScheme(Qt::ColorScheme scheme);
void setExternalLinks(const std::vector<std::string>& links);
void setHideNsfw(bool enabled);
void setListDoubleClickAction(ListAction action);
void setListHighlightNewEpisodes(bool enabled);
void setListHighlightedOnTop(bool enabled);
void setListMiddleClickAction(ListAction action);
void setListShowAiredEpisodes(bool enabled);
void setListShowAvailableEpisodes(bool enabled);
void setNotifyNotRecognized(bool enabled);
void setNotifyRecognized(bool enabled);
void setStartInTray(bool enabled);
void setStyle(const std::string& style);

}  // namespace gui::settings
