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

#include <QByteArray>
#include <QString>
#include <anisthesia.hpp>
#include <optional>
#include <string>
#include <vector>

// Window titles and focus. There is no generic way to get these on Wayland, so
// they come from the window manager:
// - KWin (KDE Plasma): a script that reports windows via D-Bus, on Wayland and X11,
// - other window managers: EWMH properties, on X11 only.

namespace track::media::platform {

struct DesktopWindow {
  qint64 processId = 0;
  QString title;
  QString className;
  bool active = false;
};

// Returns no value if there is no way to tell which windows are open. The first
// call starts following windows on KWin, so they become available later.
std::optional<std::vector<DesktopWindow>> getDesktopWindows();

// Parses the windows reported by our KWin script.
std::optional<std::vector<DesktopWindow>> parseKWinWindows(const QByteArray& json);

// Returns true if a window of the player is active, or if none of the windows can
// be associated with it (e.g. it is in the system tray). `processId` tells apart
// instances of the same player, and is allowed to be unknown to the window manager
// (e.g. the player is sandboxed).
bool isPlayerActive(const std::vector<DesktopWindow>& windows, const anisthesia::Player& player,
                    qint64 processId);

// Extracts the media title from a window title, using the format of the player.
// Returns an empty string if the player isn't playing anything.
std::string applyWindowTitleFormat(const std::string& format, const QString& title);

}  // namespace track::media::platform
