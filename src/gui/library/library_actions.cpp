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

#include "library_actions.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QObject>
#include <QUrl>
#include <algorithm>
#include <optional>

#include "gui/main/main_window.hpp"
#include "gui/main/status_bar_controller.hpp"
#include "media/anime_db.hpp"
#include "media/anime_utils.hpp"
#include "track/library.hpp"
#include "track/play.hpp"
#include "track/scanner.hpp"
#include "track/settings.hpp"

namespace gui {

namespace {

std::optional<QString> findAnimeFolder(const int animeId) {
  if (const auto* settings = anime::db()->settings(animeId)) {
    auto folder = QString::fromStdString(settings->folder);
    if (!folder.isEmpty() && QFileInfo{folder}.isDir()) return folder;
  }

  const auto libraryFolders = track::settings::libraryFolders();

  // The folder of the episodes, unless they're next to those of other anime
  for (const auto& path : track::library()->episodes(animeId)) {
    auto folder = QFileInfo{path}.path();
    const bool isRoot = std::ranges::any_of(libraryFolders, [&folder](const std::string& root) {
      return QDir{QString::fromStdString(root)} == QDir{folder};
    });
    if (!isRoot && QFileInfo{folder}.isDir()) return folder;
  }

  for (const auto& path : libraryFolders) {
    if (auto folder = track::findFolder(QString::fromStdString(path), animeId)) {
      return folder;
    }
  }

  return std::nullopt;
}

}  // namespace

void openAnimeFolder(const int animeId) {
  const auto* item = anime::db()->item(animeId);
  if (!item) return;

  if (auto folder = findAnimeFolder(animeId)) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(*folder));
    return;
  }

  QMessageBox::information(
      mainWindow(), QObject::tr("Open Folder"),
      QObject::tr("Could not find folder for %1.").arg(anime::preferredTitle(*item)));
}

void playEpisode(const int animeId, const int number) {
  const auto* item = anime::db()->item(animeId);
  if (!item) return;

  auto* statusBar = mainWindow()->statusBarController();

  if (track::playEpisode(animeId, number)) {
    statusBar->clearMessage(StatusBarController::Source::Playback);
    return;
  }

  statusBar->showMessage({
      .source = StatusBarController::Source::Playback,
      .text = QObject::tr("Could not find episode #%1 (%2).")
                  .arg(number)
                  .arg(anime::preferredTitle(*item)),
      .spin = false,
  });
}

void playNextEpisode(const int animeId) {
  if (const auto number = track::nextEpisodeNumber(animeId)) playEpisode(animeId, *number);
}

}  // namespace gui
