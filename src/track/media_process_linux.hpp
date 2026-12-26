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

#include <QStringList>
#include <anisthesia.hpp>
#include <string>
#include <vector>

// Finds media players and the files they have open via procfs. This is what the
// open_files strategy of anisthesia does on Windows.

namespace track::media::platform {

struct Process {
  qint64 id = 0;
  QStringList names;
};

// Returns the processes that belong to the current user, in ascending order of ID.
std::vector<Process> getProcesses();

// Returns the names that can identify the player that a process belongs to:
// - its executable (e.g. "/usr/bin/mpv" -> "mpv"),
// - its command name, which is what launchers and wrappers usually preserve,
// - the same names without a suffix (e.g. "kodi.bin" -> "kodi").
QStringList getProcessNames(qint64 processId);

// Returns the audio and video files that a process is reading.
std::vector<std::string> getOpenMediaFiles(qint64 processId);

// Returns true if any of the names matches any executable of the player.
bool matchesPlayer(const anisthesia::Player& player, const QStringList& names);

}  // namespace track::media::platform
