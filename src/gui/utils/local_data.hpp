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

#include <QString>
#include <QtTypes>

namespace gui {

struct FolderStats {
  int fileCount = 0;
  qint64 size = 0;  // in bytes
};

QString imageCachePath();
QString torrentFilesPath();

FolderStats folderStats(const QString& path);
// e.g. "12 files (3.4 MiB)"
QString formatFolderStats(const FolderStats& stats);

}  // namespace gui
