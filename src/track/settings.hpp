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
#include <QtTypes>
#include <chrono>
#include <string>
#include <vector>

#include "track/update_trigger.hpp"

// Settings that track owns, stored in settings.json
namespace track::settings {

inline constexpr QLatin1StringView kDetectionEnabled{"track.detection.enabled"};
inline constexpr QLatin1StringView kDetectionInterval{"track.detection.interval"};
inline constexpr QLatin1StringView kDisabledPlayers{"track.detection.disabledPlayers"};
inline constexpr QLatin1StringView kLibraryFolders{"library.folders"};
inline constexpr QLatin1StringView kLibraryMinFileSize{"library.minFileSize"};
inline constexpr QLatin1StringView kLibraryScanOnStartup{"library.scanOnStartup"};
inline constexpr QLatin1StringView kLibraryWatchFolders{"library.watchFolders"};
inline constexpr QLatin1StringView kMediaPlayer{"library.mediaPlayer"};
inline constexpr QLatin1StringView kStreamingDetectionEnabled{"track.detection.streaming.enabled"};
inline constexpr QLatin1StringView kTorrentApplication{"track.torrents.application"};
inline constexpr QLatin1StringView kTorrentAutoCheck{"track.torrents.autoCheck"};
inline constexpr QLatin1StringView kTorrentAutoCheckInterval{"track.torrents.autoCheckInterval"};
inline constexpr QLatin1StringView kTorrentAutoDownload{"track.torrents.autoDownload"};
inline constexpr QLatin1StringView kTorrentCreateSubfolder{"track.torrents.createSubfolder"};
inline constexpr QLatin1StringView kTorrentDownloadFolder{"track.torrents.downloadFolder"};
inline constexpr QLatin1StringView kTorrentExcludedKeywords{"track.torrents.excludedKeywords"};
inline constexpr QLatin1StringView kTorrentPreferredGroups{"track.torrents.preferredGroups"};
inline constexpr QLatin1StringView kTorrentResolution{"track.torrents.resolution"};
inline constexpr QLatin1StringView kTorrentSearchUrl{"track.torrents.searchUrl"};
inline constexpr QLatin1StringView kTorrentSource{"track.torrents.source"};
inline constexpr QLatin1StringView kTorrentUseAnimeFolder{"track.torrents.useAnimeFolder"};
inline constexpr QLatin1StringView kTorrentUseMagnet{"track.torrents.useMagnet"};
inline constexpr QLatin1StringView kUpdateAskToConfirm{"track.update.askToConfirm"};
inline constexpr QLatin1StringView kUpdateDelay{"track.update.delay"};
inline constexpr QLatin1StringView kUpdateLibraryOnly{"track.update.libraryOnly"};
inline constexpr QLatin1StringView kUpdatePauseWhenUnfocused{"track.update.pauseWhenUnfocused"};
inline constexpr QLatin1StringView kUpdateTrigger{"track.update.trigger"};

inline constexpr std::chrono::seconds kUpdateDelayMin{10};
inline constexpr std::chrono::seconds kUpdateDelayMax{3600};

inline constexpr std::chrono::minutes kTorrentAutoCheckIntervalMin{10};
inline constexpr std::chrono::minutes kTorrentAutoCheckIntervalMax{1440};

// Replaced with the anime title in the torrent search URL
inline constexpr QLatin1StringView kTorrentSearchPlaceholder{"%title%"};

bool detectionEnabled();
std::chrono::milliseconds detectionInterval();
std::vector<std::string> disabledPlayers();
std::vector<std::string> libraryFolders();
qint64 libraryMinFileSize();  // in bytes
bool libraryScanOnStartup();
bool libraryWatchFolders();
std::string mediaPlayer();  // empty for the default application
bool streamingDetectionEnabled();
std::string torrentApplication();
bool torrentAutoCheck();
std::chrono::minutes torrentAutoCheckInterval();
bool torrentAutoDownload();
bool torrentCreateSubfolder();
std::string torrentDownloadFolder();
std::vector<std::string> torrentExcludedKeywords();
std::vector<std::string> torrentPreferredGroups();
std::string torrentResolution();
std::string torrentSearchUrl();
std::string torrentSource();
bool torrentUseAnimeFolder();
bool torrentUseMagnet();
bool updateAskToConfirm();
std::chrono::seconds updateDelay();
bool updateLibraryOnly();
bool updatePauseWhenUnfocused();
UpdateTrigger updateTrigger();

void setDetectionEnabled(bool enabled);
void setDetectionInterval(std::chrono::milliseconds interval);
void setDisabledPlayers(const std::vector<std::string>& players);
void setLibraryFolders(const std::vector<std::string>& folders);
void setLibraryMinFileSize(qint64 bytes);
void setLibraryScanOnStartup(bool enabled);
void setLibraryWatchFolders(bool enabled);
void setMediaPlayer(const std::string& path);
void setStreamingDetectionEnabled(bool enabled);
void setTorrentApplication(const std::string& path);
void setTorrentAutoCheck(bool enabled);
void setTorrentAutoCheckInterval(std::chrono::minutes interval);
void setTorrentAutoDownload(bool enabled);
void setTorrentCreateSubfolder(bool enabled);
void setTorrentDownloadFolder(const std::string& path);
void setTorrentExcludedKeywords(const std::vector<std::string>& keywords);
void setTorrentPreferredGroups(const std::vector<std::string>& groups);
void setTorrentResolution(const std::string& resolution);
void setTorrentSearchUrl(const std::string& url);
void setTorrentSource(const std::string& url);
void setTorrentUseAnimeFolder(bool enabled);
void setTorrentUseMagnet(bool enabled);
void setUpdateAskToConfirm(bool enabled);
void setUpdateDelay(std::chrono::seconds delay);
void setUpdateLibraryOnly(bool enabled);
void setUpdatePauseWhenUnfocused(bool enabled);
void setUpdateTrigger(UpdateTrigger trigger);

}  // namespace track::settings
