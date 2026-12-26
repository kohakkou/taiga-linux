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

#include "local_data.hpp"

#include <QCoreApplication>
#include <QDirIterator>
#include <QLocale>

#include "base/string.hpp"
#include "taiga/path.hpp"

namespace gui {

QString imageCachePath() {
  return u"%1/cache"_s.arg(taiga::getDataPath());
}

QString torrentFilesPath() {
  return u"%1/torrents"_s.arg(taiga::getDataPath());
}

FolderStats folderStats(const QString& path) {
  FolderStats stats;
  QDirIterator it{path, QDir::Files, QDirIterator::Subdirectories};
  while (it.hasNext()) {
    stats.size += it.nextFileInfo().size();
    ++stats.fileCount;
  }
  return stats;
}

QString formatFolderStats(const FolderStats& stats) {
  return QCoreApplication::translate("gui::LocalData", "%1 files (%2)")
      .arg(stats.fileCount)
      .arg(QLocale::system().formattedDataSize(stats.size, 1));
}

}  // namespace gui
