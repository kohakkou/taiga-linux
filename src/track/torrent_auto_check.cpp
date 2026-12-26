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

#include "torrent_auto_check.hpp"

#include <QCoreApplication>
#include <QTimer>
#include <vector>

#include "taiga/settings_store.hpp"
#include "track/settings.hpp"
#include "track/torrent.hpp"
#include "track/torrent_feed.hpp"

namespace track::torrents {

AutoCheck::AutoCheck(QObject* parent)
    : QObject{parent}, feed_{new Feed{this}}, timer_{new QTimer{this}} {
  connect(timer_, &QTimer::timeout, this, &AutoCheck::check);
  connect(feed_, &Feed::checkFinished, this, &AutoCheck::onCheckFinished);
}

void AutoCheck::init() {
  applySettings();
  taiga::settingsStore()->observe(
      this, {settings::kTorrentAutoCheck, settings::kTorrentAutoCheckInterval},
      [this] { applySettings(); });
}

void AutoCheck::check() {
  feed_->check();
}

void AutoCheck::applySettings() {
  if (settings::torrentAutoCheck()) {
    timer_->start(settings::torrentAutoCheckInterval());
  } else {
    timer_->stop();
  }
}

void AutoCheck::onCheckFinished() {
  auto torrents = selectNewEpisodes(feed_->torrents());
  const bool isDownloading = settings::torrentAutoDownload();

  // Ones that are downloaded aren't new anymore, but the others would be notified at each check.
  if (!isDownloading) {
    std::erase_if(torrents, [this](const Torrent& torrent) {
      const auto link = QString::fromStdString(torrent.link);
      if (notified_.contains(link)) return true;
      notified_.insert(link);
      return false;
    });
  }
  if (torrents.empty()) return;

  if (isDownloading) {
    for (const auto& torrent : torrents) {
      feed()->download(torrent);
    }
  }

  emit newEpisodesFound(static_cast<int>(torrents.size()), isDownloading);
}

AutoCheck* autoCheck() {
  static auto instance = new AutoCheck{qApp};
  return instance;
}

}  // namespace track::torrents
