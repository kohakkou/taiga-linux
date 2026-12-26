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

#include <QtGlobal>
#include <algorithm>

#include "base/string.hpp"
#include "taiga/settings_store.hpp"

namespace track::settings {

bool detectionEnabled() {
  return taiga::settingsStore()->value(kDetectionEnabled, true).toBool();
}

std::chrono::milliseconds detectionInterval() {
  return std::chrono::milliseconds{taiga::settingsStore()->value(kDetectionInterval, 3000).toInt()};
}

std::vector<std::string> disabledPlayers() {
  return taiga::settingsStore()->stringList(kDisabledPlayers);
}

std::vector<std::string> libraryFolders() {
  return taiga::settingsStore()->stringList(kLibraryFolders);
}

qint64 libraryMinFileSize() {
  return taiga::settingsStore()->value(kLibraryMinFileSize, 10 * 1024 * 1024).toLongLong();
}

bool libraryScanOnStartup() {
  return taiga::settingsStore()->value(kLibraryScanOnStartup, true).toBool();
}

bool libraryWatchFolders() {
  return taiga::settingsStore()->value(kLibraryWatchFolders, true).toBool();
}

std::string mediaPlayer() {
  return taiga::settingsStore()->value(kMediaPlayer).toString().toStdString();
}

bool streamingDetectionEnabled() {
  return taiga::settingsStore()->value(kStreamingDetectionEnabled, false).toBool();
}

std::string torrentApplication() {
  return taiga::settingsStore()->value(kTorrentApplication).toString().toStdString();
}

bool torrentAutoCheck() {
  return taiga::settingsStore()->value(kTorrentAutoCheck, false).toBool();
}

std::chrono::minutes torrentAutoCheckInterval() {
  const std::chrono::minutes interval{
      taiga::settingsStore()->value(kTorrentAutoCheckInterval, 60).toInt()};
  return std::clamp(interval, kTorrentAutoCheckIntervalMin, kTorrentAutoCheckIntervalMax);
}

bool torrentAutoDownload() {
  return taiga::settingsStore()->value(kTorrentAutoDownload, false).toBool();
}

bool torrentCreateSubfolder() {
  return taiga::settingsStore()->value(kTorrentCreateSubfolder, false).toBool();
}

std::string torrentDownloadFolder() {
  return taiga::settingsStore()->value(kTorrentDownloadFolder).toString().toStdString();
}

std::vector<std::string> torrentExcludedKeywords() {
  return taiga::settingsStore()->stringList(kTorrentExcludedKeywords);
}

std::vector<std::string> torrentPreferredGroups() {
  return taiga::settingsStore()->stringList(kTorrentPreferredGroups);
}

std::string torrentResolution() {
  return taiga::settingsStore()->value(kTorrentResolution).toString().toStdString();
}

std::string torrentSearchUrl() {
  return taiga::settingsStore()
      ->value(kTorrentSearchUrl, u"https://nyaa.si/?page=rss&c=1_2&f=0&q=%title%"_s)
      .toString()
      .toStdString();
}

std::string torrentSource() {
  return taiga::settingsStore()
      ->value(kTorrentSource, u"https://nyaa.si/?page=rss&c=1_2&f=0"_s)
      .toString()
      .toStdString();
}

bool torrentUseAnimeFolder() {
  return taiga::settingsStore()->value(kTorrentUseAnimeFolder, true).toBool();
}

bool torrentUseMagnet() {
  return taiga::settingsStore()->value(kTorrentUseMagnet, false).toBool();
}

bool updateAskToConfirm() {
  return taiga::settingsStore()->value(kUpdateAskToConfirm, false).toBool();
}

std::chrono::seconds updateDelay() {
  const std::chrono::seconds delay{taiga::settingsStore()->value(kUpdateDelay, 120).toInt()};
  return std::clamp(delay, kUpdateDelayMin, kUpdateDelayMax);
}

bool updateLibraryOnly() {
  return taiga::settingsStore()->value(kUpdateLibraryOnly, false).toBool();
}

bool updatePauseWhenUnfocused() {
  return taiga::settingsStore()->value(kUpdatePauseWhenUnfocused, false).toBool();
}

UpdateTrigger updateTrigger() {
  const auto trigger = taiga::settingsStore()->value(kUpdateTrigger, u"afterDelay"_s).toString();
  if (trigger == u"onPlayerClose") return UpdateTrigger::OnPlayerClose;
  return UpdateTrigger::AfterDelay;
}

void setDetectionEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kDetectionEnabled, enabled);
}

void setDetectionInterval(const std::chrono::milliseconds interval) {
  taiga::settingsStore()->setValue(kDetectionInterval, static_cast<qint64>(interval.count()));
}

void setDisabledPlayers(const std::vector<std::string>& players) {
  taiga::settingsStore()->setStringList(kDisabledPlayers, players);
}

void setLibraryFolders(const std::vector<std::string>& folders) {
  taiga::settingsStore()->setStringList(kLibraryFolders, folders);
}

void setLibraryMinFileSize(const qint64 bytes) {
  taiga::settingsStore()->setValue(kLibraryMinFileSize, bytes);
}

void setLibraryScanOnStartup(const bool enabled) {
  taiga::settingsStore()->setValue(kLibraryScanOnStartup, enabled);
}

void setLibraryWatchFolders(const bool enabled) {
  taiga::settingsStore()->setValue(kLibraryWatchFolders, enabled);
}

void setMediaPlayer(const std::string& path) {
  taiga::settingsStore()->setValue(kMediaPlayer, path);
}

void setStreamingDetectionEnabled(const bool enabled) {
  taiga::settingsStore()->setValue(kStreamingDetectionEnabled, enabled);
}

void setTorrentApplication(const std::string& path) {
  taiga::settingsStore()->setValue(kTorrentApplication, path);
}

void setTorrentAutoCheck(const bool enabled) {
  taiga::settingsStore()->setValue(kTorrentAutoCheck, enabled);
}

void setTorrentAutoCheckInterval(const std::chrono::minutes interval) {
  taiga::settingsStore()->setValue(kTorrentAutoCheckInterval, static_cast<int>(interval.count()));
}

void setTorrentAutoDownload(const bool enabled) {
  taiga::settingsStore()->setValue(kTorrentAutoDownload, enabled);
}

void setTorrentCreateSubfolder(const bool enabled) {
  taiga::settingsStore()->setValue(kTorrentCreateSubfolder, enabled);
}

void setTorrentDownloadFolder(const std::string& path) {
  taiga::settingsStore()->setValue(kTorrentDownloadFolder, path);
}

void setTorrentExcludedKeywords(const std::vector<std::string>& keywords) {
  taiga::settingsStore()->setStringList(kTorrentExcludedKeywords, keywords);
}

void setTorrentPreferredGroups(const std::vector<std::string>& groups) {
  taiga::settingsStore()->setStringList(kTorrentPreferredGroups, groups);
}

void setTorrentResolution(const std::string& resolution) {
  taiga::settingsStore()->setValue(kTorrentResolution, resolution);
}

void setTorrentSearchUrl(const std::string& url) {
  taiga::settingsStore()->setValue(kTorrentSearchUrl, url);
}

void setTorrentSource(const std::string& url) {
  taiga::settingsStore()->setValue(kTorrentSource, url);
}

void setTorrentUseAnimeFolder(const bool enabled) {
  taiga::settingsStore()->setValue(kTorrentUseAnimeFolder, enabled);
}

void setTorrentUseMagnet(const bool enabled) {
  taiga::settingsStore()->setValue(kTorrentUseMagnet, enabled);
}

void setUpdateAskToConfirm(const bool enabled) {
  taiga::settingsStore()->setValue(kUpdateAskToConfirm, enabled);
}

void setUpdateDelay(const std::chrono::seconds delay) {
  taiga::settingsStore()->setValue(kUpdateDelay, static_cast<int>(delay.count()));
}

void setUpdateLibraryOnly(const bool enabled) {
  taiga::settingsStore()->setValue(kUpdateLibraryOnly, enabled);
}

void setUpdatePauseWhenUnfocused(const bool enabled) {
  taiga::settingsStore()->setValue(kUpdatePauseWhenUnfocused, enabled);
}

void setUpdateTrigger(const UpdateTrigger trigger) {
  const std::string slug = trigger == UpdateTrigger::OnPlayerClose ? "onPlayerClose" : "afterDelay";
  taiga::settingsStore()->setValue(kUpdateTrigger, slug);
}

}  // namespace track::settings
